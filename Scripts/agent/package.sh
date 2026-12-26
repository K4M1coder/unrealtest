#!/bin/sh
# Package the game and play the two scenarios on the packaged build.
# Usage: sh Scripts/agent/package.sh [--test-only]     Proof: Saved/Package/scenarios.txt
set -u
export MSYS_NO_PATHCONV=1
here=$(dirname "$0")
python "$here/coord.py" guard build || exit 1
python "$here/coord.py" guard editor || exit 1
root=$(cd "$here/../.." && pwd -W 2>/dev/null || pwd)
engine="/c/Program Files/Epic Games/UE_5.9/Engine/Build/BatchFiles"
log="$root/Intermediate/agent_package.log"
if [ "${1:-}" != "--test-only" ]; then
  # The packaged build groups source files: name clashes only show up there.
  "$engine/Build.bat" UnrealMCPTestEditor Win64 Development -Project="$root/UnrealMCPTest.uproject" \
    -WaitMutex -DisableAdaptiveUnity > "$log" 2>&1 || { grep -E "error" "$log" | head -20; exit 1; }
  "$engine/RunUAT.bat" BuildCookRun -project="$root/UnrealMCPTest.uproject" -noP4 -platform=Win64 \
    -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory="$root/Saved/Package" \
    -unattended -utf8output >> "$log" 2>&1
  code=$?
  grep -E "BUILD SUCCESSFUL|BUILD FAILED|AutomationTool exiting|Error:" "$log" | tail -12
  [ $code -eq 0 ] || exit $code
fi
exec python "$here/package_scenarios.py"
