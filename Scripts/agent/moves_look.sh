#!/bin/sh
# Every move on foot, filmed at a fixed step so that pictures do not break the motion: sh Scripts/agent/moves_look.sh
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=moves FIXED_FPS=60
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -UseFixedTimeStep -FPS=60 -ExitTimeout=580 -NoProgressTimeout=180 "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/moves_look.py"
