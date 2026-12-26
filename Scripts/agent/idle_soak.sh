#!/bin/sh
# Stability of an explorer left standing: no rendering, fixed step, faster than real time. IDLE_MIN=game minutes (60).
set -eu
export MSYS_NO_PATHCONV=1 PERF_NAME=idle IDLE_MIN=${IDLE_MIN:-60}
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -nullrhi -nosound -unattended -benchmark -fps=${FPS:-60} -ExitTimeout=3400 -NoProgressTimeout=300 \
  -ExecCmds="py $root/Scripts/agent/idle_soak.py"
