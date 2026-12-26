#!/bin/sh
# Films the changes of fineness of the ground with a still camera (T318). RUNS=sol,avion,descente PLACE=Grassland PLANTS=0
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=seams FIXED_FPS=30 DAYLIGHT=
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
rm -rf "$root"/Saved/Screenshots/WindowsEditor/MovieFrame* "$root"/Saved/seams
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1280 -ResY=720 -unattended -ExitTimeout=1500 -NoProgressTimeout=240 -UseFixedTimeStep -FPS=30 \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/seams_film.py"
