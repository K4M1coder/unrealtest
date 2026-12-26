#!/bin/sh
# Start the editor and wait until the MCP server and Python remote execution answer.
# Refuse when another agent holds the editor (Scripts/agent/coord.py).
python "$(dirname "$0")/coord.py" guard editor || exit 1
root=$(cd "$(dirname "$0")/../.." && pwd -W)
powershell -NoProfile -Command "Start-Process 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList ('\"' + '$root/UnrealMCPTest.uproject' + '\"'),'-unattended','-ModelContextProtocolPort=8010'"
echo "print(1)" > "$root/Intermediate/ping.py"
for i in $(seq 1 100); do powershell -NoProfile -Command "Start-Sleep 5"; if sh "$root/Scripts/agent/ue.sh" "$root/Intermediate/ping.py" >/dev/null 2>&1; then
  # Headless tests never compile materials: a broken one only shows here, as the grey default material.
  grep "Content.ProceduralPlanet.*Failed to compile Material" "$root/Saved/Logs/UnrealMCPTest.log" && { echo "editor ready, BUT a project material does not compile"; exit 1; }
  echo "editor ready"; exit 0; fi; done
echo "editor not ready"; exit 1
