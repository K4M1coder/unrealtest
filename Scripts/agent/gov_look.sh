#!/bin/sh
# E8: what the governor weighs. In a real window: -AgentMode renders off screen and hides the wait for the screen.
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=gov
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
timeout 240 "/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -unattended "$@" \
  -ExecCmds="py $root/Scripts/agent/gov_look.py"
