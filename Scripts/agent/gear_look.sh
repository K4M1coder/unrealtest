#!/bin/sh
# What the explorer holds, filmed in the running game (gear_look.py). ONLY=AXE,FIRE,BOW,ROD,LAMP keeps some.
set -eu
export MSYS_NO_PATHCONV=1
export ONLY=${ONLY:-} EVERY=${EVERY:-}
export PERF_RADIUS=${1:-10000000}
export PERF_NAME=gear
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=1300 -NoProgressTimeout=180 \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,r.MotionBlurQuality 0,py $root/Scripts/agent/gear_look.py"
