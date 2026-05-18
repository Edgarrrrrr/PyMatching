#!/usr/bin/env bash
# .cursor/harness/scripts/run_stage.sh <stage> [model]
# Drive cursor-agent in headless mode for one stage.
# Uses proxychains4 LD_PRELOAD (required for Claude model endpoints which
# bypass HTTPS_PROXY env).
# Retries on transient network errors (ECONNRESET, "Failed to reach the
# Cursor API") up to RETRIES times.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

STAGE="${1:?usage: run_stage.sh <stage> [model]}"
MODEL="${2:-${PYMATCHING_TECO_MODEL:-}}"

PROMPT_COMMON="${HARNESS_DIR}/prompts/_common.md"
PROMPT_STAGE="${HARNESS_DIR}/prompts/stage_${STAGE}.md"

for p in "${PROMPT_COMMON}" "${PROMPT_STAGE}"; do
    if [[ ! -f "${p}" ]]; then
        echo "run_stage.sh: missing prompt ${p}" >&2
        exit 2
    fi
done

if ! command -v cursor-agent >/dev/null 2>&1; then
    echo "run_stage.sh: cursor-agent not on PATH" >&2
    exit 2
fi

if [[ -z "${CURSOR_API_KEY:-}" ]]; then
    echo "run_stage.sh: CURSOR_API_KEY not set" >&2
    exit 3
fi

# Do NOT set HTTPS_PROXY — proxychains4 LD_PRELOAD handles all socket
# connections (including the per-model upstream Anthropic/OpenAI endpoints
# that cursor-agent contacts directly). HTTPS_PROXY only covers HTTP/HTTPS
# traffic and misses Claude's path.
unset HTTPS_PROXY HTTP_PROXY 2>/dev/null || true

mkdir -p "${HARNESS_DIR}/logs" "${HARNESS_DIR}/state"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
LOG="${HARNESS_DIR}/logs/stage-${STAGE}-${STAMP}.log"

echo ">>> snapshot before stage"
"${HARNESS_DIR}/scripts/snapshot.sh" "pre-${STAGE}" || true

PROMPT_TMP="$(mktemp)"
{
    cat "${PROMPT_COMMON}"
    echo
    echo "---"
    echo
    cat "${PROMPT_STAGE}"
} > "${PROMPT_TMP}"

CURSOR_ARGS=(
    --print
    --force
    --trust
    --workspace "${PYMATCHING_REPO}"
    --output-format text
)
if [[ -n "${MODEL}" ]]; then
    CURSOR_ARGS+=(--model "${MODEL}")
fi

if command -v proxychains4 >/dev/null 2>&1; then
    AGENT_CMD=(proxychains4 -q cursor-agent "${CURSOR_ARGS[@]}")
else
    AGENT_CMD=(cursor-agent "${CURSOR_ARGS[@]}")
fi

# Retry transient network errors. The agent itself does not modify any files
# until it gets a real response, so re-running on a network blip is safe.
RETRIES="${RUN_STAGE_RETRIES:-3}"
SLEEP_BETWEEN="${RUN_STAGE_SLEEP:-10}"

{
    echo "=== run_stage.sh start ${STAMP} ==="
    echo "stage:   ${STAGE}"
    echo "model:   ${MODEL:-<default>}"
    echo "prompt:  $(wc -c < "${PROMPT_TMP}") bytes"
    echo "proxy:   proxychains4 (LD_PRELOAD)"
    echo "retries: ${RETRIES}"
    echo "cmd:     ${AGENT_CMD[*]} <prompt>"
    echo
    cd "${PYMATCHING_REPO}"

    attempt=0
    while :; do
        attempt=$((attempt+1))
        echo ">>> attempt ${attempt}/${RETRIES} at $(date -u +%Y-%m-%dT%H:%M:%SZ)"
        # Capture stderr to a temp so we can grep retry-able errors.
        ERRFILE="$(mktemp)"
        "${AGENT_CMD[@]}" "$(cat "${PROMPT_TMP}")" 2>"${ERRFILE}"
        RC=$?
        cat "${ERRFILE}" >&2
        if [[ ${RC} -eq 0 ]]; then
            rm -f "${ERRFILE}"
            break
        fi
        if [[ ${attempt} -ge ${RETRIES} ]]; then
            echo ">>> exhausted ${RETRIES} attempts; giving up"
            rm -f "${ERRFILE}"
            break
        fi
        if grep -qiE "ECONNRESET|aborted|reach the cursor api|timeout|EPIPE|ETIMEDOUT" "${ERRFILE}"; then
            echo ">>> transient network error (rc=${RC}); sleeping ${SLEEP_BETWEEN}s before retry"
            sleep "${SLEEP_BETWEEN}"
            rm -f "${ERRFILE}"
            continue
        fi
        rm -f "${ERRFILE}"
        break
    done
    echo
    echo "=== run_stage.sh end rc=${RC} attempts=${attempt} ==="
} 2>&1 | tee "${LOG}"

RC=${PIPESTATUS[0]}
rm -f "${PROMPT_TMP}"

if [[ -f "${HARNESS_DIR}/state/STATUS.json" ]]; then
    echo
    echo "--- STATUS.json after run ---"
    cat "${HARNESS_DIR}/state/STATUS.json"
fi

echo "log: ${LOG}"
exit ${RC}
