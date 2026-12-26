#!/bin/sh
# Long session (E5) in a standalone game at the given radius in cm (default 100 km), 900 s by default. Result: Saved/soak_<radius>.json
set -eu
export MSYS_NO_PATHCONV=1
export PERF_RADIUS=${1:-10000000}
export PERF_SECONDS=${2:-900}
export PERF_NAME=soak
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -DisablePlugins=ExternalGPUStatistics -ExitTimeout=1500 -NoProgressTimeout=240 -windowed -ResX=1920 -ResY=1080 -unattended \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/perf_soak.py"
