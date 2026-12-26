#!/bin/sh
# The pages of the menu, in a real window. Result: Saved/menu_<radius>.json and Saved/Screenshots
# MENU_CARD="<name of a card>" also asks for that card; MENU_RESTART=1 accepts the new start (the second game stays open: close it).
# No -AgentMode here: it adds -RenderOffScreen and the frame times triple (walk 21 ms to 75 ms, measured 2026-12-19).
set -eu
export MSYS_NO_PATHCONV=1
export PERF_RADIUS=${1:-10000000}
export PERF_SECONDS=${2:-330}
export PERF_NAME=menu
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
# The walk changes the player's own settings: they are put back.
kept="$root/Saved/Config/WindowsEditor/GameUserSettings.ini"
[ -f "$kept" ] && cp "$kept" "$kept.menu_look"
trap '[ -f "$kept.menu_look" ] && mv "$kept.menu_look" "$kept"' EXIT
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe" "$root/UnrealMCPTest.uproject" \
  /Game/ProceduralPlanet/PlanetExplorer -game -windowed -ResX=1920 -ResY=1080 -PlanetMenu \
  -ExecCmds="t.MaxFPS 0,r.VSync 0,py $root/Scripts/agent/menu_look.py"
