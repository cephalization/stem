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

# load_env: puts the keys in the git-ignored .env (see .env.example) into the environment
# of the stem binaries a script runs. Lines that are empty or unset are skipped, so an
# empty `ANTHROPIC_API_KEY=` never hides a key already in the environment. Nothing is
# printed: never `set -x`, echo or log around this, and never pass a key on a command line.
load_env() {
    [ -f "$ROOT/.env" ] || return 0
    while IFS= read -r line || [ -n "$line" ]; do
        case $line in ''|'#'*) continue ;; esac
        name=${line%%=*}
        value=${line#*=}
        [ "$name" != "$line" ] && [ -n "$value" ] || continue
        case $name in *[!A-Za-z0-9_]*|[0-9]*) continue ;; esac
        # A value may be wrapped in one pair of quotes.
        case $value in \"*\") value=${value#\"}; value=${value%\"} ;; \'*\') value=${value#\'}; value=${value%\'} ;; esac
        export "$name=$value"
    done < "$ROOT/.env"
    unset line name value
}
