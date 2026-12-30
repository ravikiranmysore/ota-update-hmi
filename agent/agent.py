"""Read-only support agent: status -> search -> answer -> check."""
import asyncio
import json
import os
import re
import sys
from pathlib import Path
from typing import TypedDict

from langgraph.graph import END, START, StateGraph
from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

SERVER = Path(__file__).resolve().parent.parent / "mcp_server" / "server.py"
MODEL = os.environ.get("GEMINI_MODEL", "gemini-3.5-flash-lite")
UNSURE = "Not sure. No matching procedure supports an answer."


class State(TypedDict, total=False):
    question: str
    vehicles: list
    procedures: list
    answer: str


async def call_tool(name: str, args: dict) -> str:
    params = StdioServerParameters(
        command=sys.executable, args=[str(SERVER)],
        env={"OTA_ROLE": os.environ.get("OTA_ROLE", "owner")})  # no API key here
    async with stdio_client(params) as (read, write):
        async with ClientSession(read, write) as session:
            await session.initialize()
            result = await session.call_tool(name, args)
            return result.content[0].text


async def read_status(state: State) -> State:
    text = await call_tool("list_vehicles", {})
    cars = json.loads(text) if text.startswith("[") else []
    named = [c for c in cars if c["name"].lower() in state["question"].lower()]
    return {"vehicles": named or cars}


async def find_procedures(state: State) -> State:
    # Use vehicle reasons only if the question is about a car or a block,
    # so that unrelated questions find nothing.
    question = state["question"].lower()
    about_fleet = "block" in question or any(
        c["name"].lower() in question for c in state["vehicles"])
    reasons = " ".join(c["reason"] for c in state["vehicles"]) if about_fleet else ""
    text = await call_tool("search_procedures",
                           {"query": state["question"] + " " + reasons})
    return {"procedures": json.loads(text) if text.startswith("[") else []}


def ask_model(prompt: str, procedures: list) -> str:
    if not os.environ.get("GEMINI_API_KEY"):  # fake model for testing
        first = procedures[0]
        return f"[no API key] {first['text']} ({first['id']})"
    from google import genai
    with genai.Client() as client:
        reply = client.models.generate_content(model=MODEL, contents=prompt)
    return reply.text or ""

def write_answer(state: State) -> State:
    if not state["procedures"]:
        return {"answer": UNSURE}  # no model call, no tokens used
    prompt = (
        "Answer in at most 3 short sentences. Use only the data below. "
        "Cite the procedure ID, for example PR-01. You cannot approve updates. If an approval is needed, say the user approves it in the HMI.\n"
        f"Vehicles: {json.dumps(state['vehicles'])}\n"
        f"Procedures: {json.dumps(state['procedures'])}\n"
        f"Question: {state['question']}")
    return {"answer": ask_model(prompt, state["procedures"])}


def check_answer(state: State) -> State:
    cited = set(re.findall(r"PR-\d+", state["answer"]))
    found = {p["id"] for p in state["procedures"]}
    return {"answer": state["answer"] if cited and cited <= found else UNSURE}


def build():
    graph = StateGraph(State)
    steps = [("status", read_status), ("search", find_procedures),
             ("answer", write_answer), ("check", check_answer)]
    previous = START
    for name, step in steps:
        graph.add_node(name, step)
        graph.add_edge(previous, name)
        previous = name
    graph.add_edge(previous, END)
    return graph.compile()


async def main():
    question = " ".join(sys.argv[1:]) or "Why is Car B blocked?"
    result = await build().ainvoke({"question": question})
    print(result["answer"])


if __name__ == "__main__":
    asyncio.run(main())
