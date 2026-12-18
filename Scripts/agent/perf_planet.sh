#!/bin/sh
# Standalone-game frame times on a planet of the given radius in cm (default 3 km): walk, forest, car, plane.
# Usage: sh Scripts/agent/perf_planet.sh [radius_cm]   -> Saved/perf_planet_<radius>.json
set -eu
export MSYS_NO_PATHCONV=1
export PERF_RADIUS=${1:-300000}
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/CodexMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -ExitTimeout=900 -NoProgressTimeout=240 -windowed -ResX=1920 -ResY=1080 -unattended \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/perf_planet.py"
