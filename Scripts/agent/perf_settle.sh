#!/bin/sh
# Cost of each quality setting at one place: sh Scripts/agent/perf_settle.sh [biome]   -> Saved/tune_<biome>_10000000.json
set -eu
export MSYS_NO_PATHCONV=1
export BIOME=${1:-Forest}; [ $# -gt 0 ] && shift
export PERF_NAME=settle_$BIOME
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=900 -NoProgressTimeout=180 "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,r.GPUCsvStatsEnabled 1,py $root/Scripts/agent/perf_settle.py"
