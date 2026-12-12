#!/bin/sh
# Start the editor and wait until the MCP server and Python remote execution answer.
root=$(cd "$(dirname "$0")/../.." && pwd -W)
powershell -NoProfile -Command "Start-Process 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList ('\"' + '$root/CodexMCPTest.uproject' + '\"'),'-unattended'"
echo "print(1)" > "$root/Intermediate/ping.py"
for i in $(seq 1 100); do powershell -NoProfile -Command "Start-Sleep 5"; if sh "$root/Scripts/agent/ue.sh" "$root/Intermediate/ping.py" >/dev/null 2>&1; then echo "editor ready"; exit 0; fi; done
echo "editor not ready"; exit 1
