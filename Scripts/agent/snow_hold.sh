#!/bin/sh
# Does settled snow stay put on what moves? sh Scripts/agent/snow_hold.sh (ONLY=BOAT,PLANE COVER=0.6)
set -eu
export MSYS_NO_PATHCONV=1
export DAYLIGHT=${DAYLIGHT:-}
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=hold
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=900 -NoProgressTimeout=180 \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/snow_hold.py"
