#!/bin/sh
# Banks and current of the rivers: sh Scripts/agent/river_look.sh
set -eu
export MSYS_NO_PATHCONV=1 PERF_NAME=river
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -UseFixedTimeStep -FPS=30 -ExitTimeout=600 -NoProgressTimeout=120 ${CVARS:+-dpcvars=$CVARS} "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/river_look.py"
