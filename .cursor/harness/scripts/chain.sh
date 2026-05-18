#!/usr/bin/env bash
# .cursor/harness/scripts/chain.sh [stage1 stage2 ...]
# Run a sequence of run_stage.sh invocations back-to-back. After each stage,
# inspect the log for STAGE_<name>_DONE / STAGE_<name>_BLOCKED. Stop on
# anything that is not a clean DONE. Also stop if any of the four guard
# scripts (build/test_teco/smoke/test_cpu_safety) reports STATUS=FAIL when
# re-run independently after the agent claims DONE.
#
# Default chain: flooder -> matcher -> driver -> kernel_glue -> diff_tier1 -> diff_surface
#
# Model picked up from PYMATCHING_TECO_MODEL (env) or default below.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

DEFAULT_CHAIN=(flooder matcher driver kernel_glue diff_tier1 diff_surface)
STAGES=("${@:-${DEFAULT_CHAIN[@]}}")
if [[ "$#" -eq 0 ]]; then
    STAGES=("${DEFAULT_CHAIN[@]}")
fi

: "${PYMATCHING_TECO_MODEL:=claude-4.6-opus-high-thinking}"
export PYMATCHING_TECO_MODEL

mkdir -p "${HARNESS_DIR}/logs"
CHAIN_STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
CHAIN_LOG="${HARNESS_DIR}/logs/chain-${CHAIN_STAMP}.log"

# Tiny helper: re-run the four guard scripts and check all PASS.
verify_guards() {
    local stage="$1"
    local rc=0
    for sh in build.sh test_teco.sh smoke.sh test_cpu_safety.sh; do
        echo ">>> verify ${stage}: ${sh}"
        if ! "${HARNESS_DIR}/scripts/${sh}" 2>&1 | tail -3; then
            echo "verify_guards: ${sh} failed for stage ${stage}"
            rc=1
        fi
    done
    return $rc
}

{
    echo "=== chain.sh start ${CHAIN_STAMP} ==="
    echo "stages:  ${STAGES[*]}"
    echo "model:   ${PYMATCHING_TECO_MODEL}"
    echo

    for stage in "${STAGES[@]}"; do
        STAGE_STAMP="$(date -u +%Y-%m-%dT%H:%M:%SZ)"
        echo
        echo "================================================================"
        echo "[chain] ${STAGE_STAMP} starting stage: ${stage}"
        echo "================================================================"

        "${HARNESS_DIR}/scripts/run_stage.sh" "${stage}" "${PYMATCHING_TECO_MODEL}"
        AGENT_RC=$?

        # Find the most recent stage log (run_stage.sh names them with UTC ts).
        LATEST_LOG="$(ls -1t "${HARNESS_DIR}/logs/stage-${stage}-"*.log 2>/dev/null | head -1)"
        if [[ -z "${LATEST_LOG}" ]]; then
            echo "[chain] no log for stage ${stage}; aborting"
            echo "STATUS=FAIL stage=${stage} reason=no_log"
            exit 1
        fi

        echo
        echo "[chain] stage ${stage} agent rc=${AGENT_RC}"

        if grep -qE "^STAGE_$(echo "${stage}" | tr '[:lower:]' '[:upper:]')_DONE$" "${LATEST_LOG}"; then
            echo "[chain] ${stage}: agent printed DONE marker"
        elif grep -qE "^STAGE_$(echo "${stage}" | tr '[:lower:]' '[:upper:]')_BLOCKED" "${LATEST_LOG}"; then
            REASON="$(grep -oE "^STAGE_$(echo "${stage}" | tr '[:lower:]' '[:upper:]')_BLOCKED.*" "${LATEST_LOG}" | head -1)"
            echo "[chain] ${stage}: BLOCKED -> ${REASON}"
            echo "STATUS=BLOCKED stage=${stage} reason=${REASON}"
            exit 2
        else
            echo "[chain] ${stage}: no terminator found in log; treating as failure"
            echo "STATUS=FAIL stage=${stage} reason=no_terminator agent_rc=${AGENT_RC}"
            exit 3
        fi

        echo
        echo "[chain] verifying guards for ${stage}"
        if ! verify_guards "${stage}"; then
            echo "[chain] ${stage}: guards failed even though DONE was printed"
            echo "STATUS=FAIL stage=${stage} reason=guards_failed"
            exit 4
        fi

        echo "[chain] STATUS.json after ${stage}:"
        cat "${HARNESS_DIR}/state/STATUS.json"
        echo

        echo "[chain] git head after ${stage}: $(cd "${PYMATCHING_REPO}" && git rev-parse --short HEAD)"
    done

    echo
    echo "=== chain.sh end all stages completed ==="
    echo "STATUS=PASS stages=${#STAGES[@]}"
} 2>&1 | tee "${CHAIN_LOG}"

RC=${PIPESTATUS[0]}
echo "chain log: ${CHAIN_LOG}"
exit ${RC}
