#!/bin/sh
# Every change of view, frame by frame: sh Scripts/agent/view_look.sh -> Saved/view_10000000.json
set -eu
export MSYS_NO_PATHCONV=1 PERF_NAME=view PERF_RADIUS=10000000 SHOTS=${SHOTS:-}
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=600 -NoProgressTimeout=120 "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/view_look.py"
