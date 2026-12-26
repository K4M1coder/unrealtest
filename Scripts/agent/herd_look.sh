#!/bin/sh
# Groups of animals: what they do, how they look, what they cost (G27). Pictures: Saved/Screenshots, figures: Saved/herd_10000000.json
set -eu
export MSYS_NO_PATHCONV=1
export DAYLIGHT=${DAYLIGHT:-}
export SPECIES=${SPECIES:-}
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=herd
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=900 -NoProgressTimeout=180 \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,r.MotionBlurQuality 0,py $root/Scripts/agent/herd_look.py"
