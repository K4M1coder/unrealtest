#!/bin/sh
# Run one deterministic, real-input scenario in a standalone game.
# Usage: sh Scripts/agent/scenario.sh [scenario.json [-PlanetSeed=N ...]]
set -eu
# Git Bash would turn the /Game/... map path into a Windows path.
export MSYS_NO_PATHCONV=1
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
scenario=${1:-"$root/Scripts/scenarios/gait.json"}
[ $# -gt 0 ] && shift
case "$scenario" in
  /*|?:/*) ;;
  *) scenario="$root/$scenario" ;;
esac
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -AgentMode -ExitTimeout=900 -NoProgressTimeout=240 -benchmark -fps=60 -unattended -windowed \
  "-PlanetScenario=$scenario" "$@"
