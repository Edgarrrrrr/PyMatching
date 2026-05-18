#!/usr/bin/env bash
# .cursor/harness/scripts/run_stage.sh <stage> [model]
# Drive cursor-agent in headless mode for one stage.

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
    echo "run_stage.sh: cursor-agent not on PATH (need ~/.local/bin/cursor-agent)" >&2
    exit 2
fi

if [[ -z "${CURSOR_API_KEY:-}" ]]; then
    echo "run_stage.sh: CURSOR_API_KEY not set. Add it to ~/.cursor/cli-secrets.env or export before run." >&2
    exit 3
fi

# cursor-agent prefers HTTPS_PROXY env vars over proxychains4's LD_PRELOAD
# (proxychains is flaky inside the cursor-agent worker subprocess; the env
# var approach goes straight through node's HTTP agent.)
export HTTPS_PROXY="${HTTPS_PROXY:-http://127.0.0.1:7899}"
export HTTP_PROXY="${HTTP_PROXY:-http://127.0.0.1:7899}"
export NO_PROXY="${NO_PROXY:-localhost,127.0.0.1}"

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

AGENT_CMD=(cursor-agent "${CURSOR_ARGS[@]}")

{
    echo "=== run_stage.sh start ${STAMP} ==="
    echo "stage:   ${STAGE}"
    echo "model:   ${MODEL:-<default>}"
    echo "prompt:  $(wc -c < "${PROMPT_TMP}") bytes"
    echo "proxy:   HTTPS_PROXY=${HTTPS_PROXY}"
    echo "cmd:     ${AGENT_CMD[*]} <prompt>"
    echo
    cd "${PYMATCHING_REPO}"
    "${AGENT_CMD[@]}" "$(cat "${PROMPT_TMP}")"
    RC=$?
    echo
    echo "=== run_stage.sh end rc=${RC} ==="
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
