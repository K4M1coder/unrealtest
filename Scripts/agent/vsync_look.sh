#!/bin/sh
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=vsync
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
timeout 300 "/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -ModelContextProtocolPort=8010 -windowed -ResX=1920 -ResY=1080 -unattended "$@" \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/vsync_look.py"
