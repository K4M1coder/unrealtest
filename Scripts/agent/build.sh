#!/bin/sh
# Compile the editor target. Close the editor first when headers or modules changed.
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
"/c/Program Files/Epic Games/UE_5.8/Engine/Build/BatchFiles/Build.bat" CodexMCPTestEditor Win64 Development -Project="$root/CodexMCPTest.uproject" -WaitMutex > "$root/Intermediate/agent_build.log" 2>&1
code=$?
grep -E "error|Result|Total execution" "$root/Intermediate/agent_build.log" | head -30
exit $code
