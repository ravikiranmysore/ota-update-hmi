"""Read-only MCP server for the OTA update HMI.

There is deliberately no approve tool: only a person approves, in the HMI.
"""
import json
import os
from pathlib import Path

from mcp.server import MCPServer

from search import search

ROOT = Path(__file__).resolve().parent.parent
STATUS = ROOT / "fleet_status.json"
# Set in the client config, so the agent cannot choose its own role.
ROLE = os.environ.get("OTA_ROLE", "owner")

mcp = MCPServer("ota-fleet")


@mcp.tool()
def list_vehicles() -> str:
    """Current state of all simulated vehicles, as last saved by the HMI."""
    if not STATUS.is_file():
        return "No status yet. Start the HMI first."
    keys = ("name", "state", "info", "reason")
    data = json.loads(STATUS.read_text(encoding="utf-8"))
    return json.dumps([{k: v[k] for k in keys} for v in data], indent=2)


@mcp.tool()
def list_requirements() -> str:
    """Safety and approval rules of the update process."""
    return (ROOT / "docs" / "requirements.md").read_text(encoding="utf-8")


@mcp.tool()
def search_procedures(query: str) -> str:
    """Find update procedures that the configured role may see."""
    hits = search(query, ROLE)
    return json.dumps(hits, indent=2) if hits else "No procedure found."


if __name__ == "__main__":
    mcp.run()
