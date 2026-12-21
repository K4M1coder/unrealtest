#!/bin/sh
# Standalone collision test. Use a separate real-window run for FPS measurements.
set -eu
export MSYS_NO_PATHCONV=1
export DAYLIGHT=${DAYLIGHT:-}
export DRIVE_S=${DRIVE_S:-10}
export STEER=${STEER:-0}
export AIM_TREE=${AIM_TREE:-}
export AIM=${AIM:-}
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=damage
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/CodexMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -ModelContextProtocolPort=8010 -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=240 -NoProgressTimeout=120 \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/damage_look.py"
