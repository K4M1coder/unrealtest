#!/bin/sh
# Woods with and without whole leaves far away (T307): sh Scripts/agent/woods_look.sh
# No -AgentMode here: it adds -RenderOffScreen and the frame times triple (measured 2026-12-19).
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=woods
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended -ExitTimeout=580 -NoProgressTimeout=180 "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/woods_look.py"
