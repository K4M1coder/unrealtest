#!/bin/sh
set -eu
export MSYS_NO_PATHCONV=1
export PERF_NAME=shore DAYLIGHT=1
exec python "$(dirname "$0")/survey.py" shore "$@"
