#!/bin/sh
# Frame times on foot, in flight and in orbit, with the worst frames: sh Scripts/agent/perf_tour.sh [-PlanetQuality=0]
# No -AgentMode here: it adds -RenderOffScreen and the frame times triple (measured 2026-12-19).
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=tour
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=580 -NoProgressTimeout=180 "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/perf_tour.py"
