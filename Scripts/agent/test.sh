#!/bin/sh
# Run the automation tests headless. Usage: test.sh [filter]   (report: Intermediate/agent_test.log)
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
log="$root/Intermediate/agent_test.log"
"/c/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$root/CodexMCPTest.uproject" \
  -ExecCmds="Automation RunTests ${1:-CodexMCPTest};Quit" -unattended -nullrhi -nosplash -nosound -abslog="$log" >/dev/null 2>&1
passed=$(grep -c "Result={Success}" "$log")
failed=$(grep -c "Result={Fail" "$log")
grep -E "Result=\{Fail|Error: Expected" "$log" | head -20
echo "tests: $passed passed, $failed failed"
[ "$failed" -eq 0 ] && [ "$passed" -gt 0 ]
