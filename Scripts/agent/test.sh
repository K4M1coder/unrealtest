#!/bin/sh
# Run the automation tests headless. Usage: test.sh [filter]   (report: Intermediate/agent_test.log)
root=$(cd "$(dirname "$0")/../.." && pwd -W 2>/dev/null || pwd)
log="$root/Intermediate/agent_test.log"
"/c/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$root/UnrealMCPTest.uproject" \
  -AgentMode -ExitTimeout=1800 -NoProgressTimeout=600 \
  -ExecCmds="Automation RunTests ${1:-UnrealMCPTest};Quit" -TestExit="Automation Test Queue Empty" -unattended -nullrhi -nosplash -nosound -abslog="$log" >/dev/null 2>&1
code=$?
# The exit code (0 ok, 1 error, 3 crash, 124 timeout, 125 no progress, 126 hang) and the result file tell more than the log.
result=$(ls -t "$root"/Saved/Logs/UnrealEditor-Cmd-*.result.json 2>/dev/null | head -1)
[ -n "$result" ] && echo "exit $code, $(basename "$result"): $(tr -d '\n ' < "$result" | cut -c1-300)"
passed=$(grep -c "Result={Success}" "$log")
failed=$(grep -c "Result={Fail" "$log")
grep -E "Result=\{Fail|Error: Expected" "$log" | head -20
echo "tests: $passed passed, $failed failed"
[ "$failed" -eq 0 ] && [ "$passed" -gt 0 ]
