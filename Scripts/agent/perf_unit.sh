#!/bin/sh
# Forest, orbital camera and plane. AgentMode rendering costs can differ from on-screen play.
set -eu
python "$(dirname "$0")/coord.py" guard editor
export MSYS_NO_PATHCONV=1
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=${PERF_NAME:-unit_$(date +%Y%m%d_%H%M%S)}
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -ExitTimeout=600 -NoProgressTimeout=180 -windowed -ResX=1920 -ResY=1080 -unattended \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/perf_unit.py"
