#!/bin/sh
# Standalone-game measurement on a planet of the given radius in cm (default 100 km). Pictures: Saved/Screenshots
# No -AgentMode here: it adds -RenderOffScreen and the frame times triple (walk 21 ms to 75 ms, measured 2026-12-19).
set -eu
export MSYS_NO_PATHCONV=1
export DAYLIGHT=${DAYLIGHT:-} ORDER=${ORDER:-} PROBE=${PROBE:-} COST=${COST:-} VEIL=${VEIL:-}
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=hair
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=900 -NoProgressTimeout=180 ${CVARS:+-dpcvars=$CVARS} \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,r.MotionBlurQuality 0,py $root/Scripts/agent/hair_look.py"
