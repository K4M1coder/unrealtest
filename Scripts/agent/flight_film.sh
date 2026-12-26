#!/bin/sh
# Films a fast flight frame by frame (FILM frames, 0 = no pictures, real time). Extra arguments go to the game.
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=film DAYLIGHT=1
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
rm -rf "$root"/Saved/Screenshots/WindowsEditor/MovieFrame*
step="-UseFixedTimeStep -FPS=40"
[ "${FILM:-900}" = 0 ] && step=""
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1280 -ResY=720 -unattended $step "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,r.GPUCsvStatsEnabled 1,py $root/Scripts/agent/flight_film.py"
