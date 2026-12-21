#!/bin/sh
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=keyboard
exec python "$(dirname "$0")/survey.py" keyboard "$@"
