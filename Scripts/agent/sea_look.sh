#!/bin/sh
# The sea from the air: sh Scripts/agent/sea_look.sh
set -eu
export MSYS_NO_PATHCONV=1 PERF_NAME=sea
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=600 -NoProgressTimeout=120 ${CVARS:+-dpcvars=$CVARS} "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/sea_look.py"
