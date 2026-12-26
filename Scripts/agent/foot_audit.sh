#!/bin/sh
# T200: foot sweeps of the animation cast by the million, looking for an invalid hit. No rendering. AUDIT_COUNT per biome (500000).
set -eu
export MSYS_NO_PATHCONV=1 PERF_NAME=foot_audit
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -nullrhi -nosound -unattended -ExitTimeout=3400 -NoProgressTimeout=300 \
  -ExecCmds="py $root/Scripts/agent/foot_audit.py"
