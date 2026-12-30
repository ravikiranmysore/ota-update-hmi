# OTA Update HMI (simulation)

A Qt/QML screen to approve software updates for five simulated vehicles, with a small support agent that explains why an update is blocked.

All vehicles, procedures and package checks are made up. Nothing is flashed.

![Screenshot](docs/screenshot.png)

**Tech:** Qt/QML, C++17, GoogleTest, Python, MCP, LangGraph, Gemini, RAG (keyword search)

## What it does

- Starts an update only after the user approves it
- Blocks an install if the vehicle is moving, the battery is below 50 % or the package is not verified
- Keeps the old version if an install fails
- Explains a blocked update with a cited procedure

## How it fits together

```mermaid
flowchart LR
    U[User] --> H[Qt/QML HMI]
    H --> R[C++ rules]
    H --> F[fleet_status.json]
    F --> M[MCP server, read only]
    P[procedures.json] --> M
    M --> A[LangGraph agent]
    A --> G[Gemini]
```

The C++ rules decide. The agent only reads and explains. It has no approve tool.

## Run the HMI

1. Open `CMakeLists.txt` in Qt Creator (Qt 6, MinGW).
2. Build and run `ota_hmi`.

The first build downloads GoogleTest. Run the rule tests from **Tools > Tests**.

## Run the agent (Windows PowerShell)

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r agent\requirements.txt
.\.venv\Scripts\python.exe agent\test_agent.py
.\.venv\Scripts\python.exe mcp_server\test_search.py
$env:GEMINI_API_KEY="your-key"
.\.venv\Scripts\python.exe agent\agent.py "Why is Car B blocked?"
```

Start the HMI and click **Approve** on Car B first. Without a key, the agent uses a fake model.

## Limits

- Retrieval is keyword search over four short procedures.
- The citation check confirms the procedure was found, not that the answer is correct.
- Role filtering is a demo, not access security.
- Package verification is a flag, not real code signing.
