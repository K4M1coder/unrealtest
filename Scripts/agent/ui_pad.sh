#!/bin/sh
# Help and prompts with the gamepad, then the keyboard (E6). Pictures in Saved/Screenshots.
set -eu
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
export PERF_RADIUS=10000000 PERF_SECONDS=120 PERF_NAME=ui_pad
sh "$root/Scripts/agent/scenario.sh" Scripts/scenarios/pad_help.json -ResX=1920 -ResY=1080 "-ExecCmds=py $root/Scripts/agent/ui_pad.py"
