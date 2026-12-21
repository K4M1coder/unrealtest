#!/bin/sh
# Standalone collision test. Use a separate real-window run for FPS measurements.
set -eu
export MSYS_NO_PATHCONV=1
export DAYLIGHT=${DAYLIGHT:-}
export DRIVE_S=${DRIVE_S:-10}
export STEER=${STEER:-0}
export AIM_TREE=${AIM_TREE:-}
export AIM=${AIM:-}
export PERF_RADIUS=${1:-10000000}

export PERF_NAME=damage
exec python "$(dirname "$0")/survey.py" damage "$@"
