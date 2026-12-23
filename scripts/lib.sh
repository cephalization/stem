# Sourced by the other scripts. Sets ROOT, puts the pinned Blood on PATH, and provides
# `blood_run`, which every script uses instead of calling `blood` in a pipeline:
# piping `blood` output has hung shells, so output always goes to a log file first.
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd -P)
export PATH="$HOME/.blood/bin:$PATH"
BLOOD_VERSION=$(cat "$ROOT/.blood-version")
LOGS="$ROOT/build/logs"
mkdir -p "$LOGS"

need_blood() {
    have=$(blood --version 2>/dev/null </dev/null | awk 'NR==1 {print $2}')
    if [ "$have" != "$BLOOD_VERSION" ]; then
        echo "error: need blood $BLOOD_VERSION, found '${have:-none}'. Run scripts/setup." >&2
        exit 1
    fi
}

# blood_run NAME ARGS...: runs `blood ARGS` from the repo root, logs to build/logs/NAME.log,
# prints the last lines, and returns blood's exit status.
blood_run() {
    name=$1; shift
    (cd "$ROOT" && blood "$@" > "$LOGS/$name.log" 2>&1 </dev/null)
    status=$?
    tail -n "${BLOOD_TAIL:-25}" "$LOGS/$name.log"
    return $status
}
