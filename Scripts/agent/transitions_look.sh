#!/bin/sh
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=transitions
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
timeout 240 "/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/CodexMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -ExitTimeout=220 -NoProgressTimeout=120 -windowed -ResX=1920 -ResY=1080 -unattended "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/transitions_look.py"
