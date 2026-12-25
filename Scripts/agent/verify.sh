#!/bin/sh
# Everything that must pass before merging. Close the editor first (32 GB of RAM).
# Raw logs are kept in Saved/Verify/<date>-<revision>/, with their fingerprints in summary.txt.
dir=$(dirname "$0")
root=$(cd "$dir/../.." && pwd -W 2>/dev/null || pwd)
cd "$root" || exit 1
out="$root/Saved/Verify/$(date +%Y%m%d-%H%M%S)-$(git rev-parse --short HEAD)"
mkdir -p "$out"
git status --porcelain -- Source Config Scripts Content > "$out/uncommitted.txt"
status=0

digest="C:/Program Files/Epic Games/UE_5.9/Engine/Extras/AgentTools/ue_log_digest.py"
baseline="$root/Saved/Verify/baseline"
mkdir -p "$baseline"

# A good run keeps its logs as the reference; a failure shows what changed against it, a few lines instead of the raw log.
digest_of() {
    log=$1
    [ -f "$log" ] || return 0
    if [ -f "$baseline/$(basename "$log")" ]; then
        python "$digest" "$log" --baseline "$baseline/$(basename "$log")" --top 8 2>&1 | head -30
    else
        python "$digest" "$log" --top 8 2>&1 | head -30
    fi
}

step() {
    name=$1
    shift
    if "$@" > "$out/$name.log" 2>&1; then
        echo "ok    $name" | tee -a "$out/summary.txt"
        for log in "$out/$name.log" "$out/scenario-game.log" "$out/automation.log" "$out/build-full.log"; do
            case "$(basename "$log")" in "$name.log"|scenario-game.log|automation.log|build-full.log) [ -f "$log" ] && cp "$log" "$baseline/" ;; esac
        done
    else
        echo "ECHEC $name (voir $out/$name.log)" | tee -a "$out/summary.txt"
        for log in "$out/$name.log" "$out/scenario-game.log" "$out/automation.log"; do
            case "$name:$(basename "$log")" in
                scenario:scenario-game.log|tests:automation.log|build:build-full.log|"$name:$name.log") echo "--- digest $(basename "$log")"; digest_of "$log" ;;
            esac
        done
        status=1
    fi
}

# The default scenario, standalone: it must pass and no material may fail to compile.
scenario() {
    sh "$dir/scenario.sh" "$root/Scripts/scenarios/gait.json" -abslog="$out/scenario-game.log"
    grep -q "PlanetScenario: PASS" "$out/scenario-game.log" || return 1
    ! grep -E "Failed to compile Material|Material .* failed to compile" "$out/scenario-game.log"
}

unit() {
    python "$dir/test_coord.py" && python "$dir/test_tasks.py" && python "$dir/test_lots.py" && python "$dir/test_slot.py" && python "$dir/test_impact.py" && python "$dir/test_security.py" && (cd factory && python -B -m unittest discover -s tests)
}

tests() {
    sh "$dir/test.sh" || return 1
    cp "$root/Intermediate/agent_test.log" "$out/automation.log"
}

build() {
    sh "$dir/build.sh"
    code=$?
    cp "$root/Intermediate/agent_build.log" "$out/build-full.log"
    return $code
}

step suivi python "$dir/tasks.py" check
step commits python "$dir/tasks.py" commits
step lfs git lfs fsck --pointers HEAD
step unit unit
step build build
step tests tests
step scenario scenario
(cd "$out" && sha256sum ./*.log) >> "$out/summary.txt"
exit $status
