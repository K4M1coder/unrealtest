#!/bin/sh
# Compile the editor target. Close the editor first when headers or modules changed.
# FULL=1: files being edited are grouped with the others, as once committed. Do it before a commit: names clash only then.
# Refuse when another agent holds the build (Scripts/agent/coord.py).
python "$(dirname "$0")/coord.py" guard build || exit 1
# Refuse when another agent holds the editor (Scripts/agent/coord.py).
python "$(dirname "$0")/coord.py" guard editor || exit 1
sh "$(dirname "$0")/cargo_rules.sh" || exit 1
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" UnrealMCPTestEditor Win64 Development -Project="$root/UnrealMCPTest.uproject" -WaitMutex ${FULL:+-DisableAdaptiveUnity} > "$root/Intermediate/agent_build.log" 2>&1
code=$?
grep -E "error|Result|Total execution" "$root/Intermediate/agent_build.log" | head -30
exit $code
