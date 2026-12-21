#!/bin/sh
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=camera
exec python "$(dirname "$0")/survey.py" camera "$@"
