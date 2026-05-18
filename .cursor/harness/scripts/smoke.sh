#!/usr/bin/env bash
# .cursor/harness/scripts/smoke.sh
# Run the standalone tecocc-built decode kernel smoke binary.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

mkdir -p "${HARNESS_DIR}/logs"
LOG="${HARNESS_DIR}/logs/smoke-$(date -u +%Y%m%dT%H%M%SZ).log"

SMOKE_BIN="${PYMATCHING_BUILD_TECO}/pymatching_teco_decode_kernel.out"
if [[ ! -x "${SMOKE_BIN}" ]]; then
    echo "smoke.sh: ${SMOKE_BIN} missing; run build.sh first" >&2
    echo "STATUS=FAIL stage=missing_binary"
    exit 1
fi

{
    echo "=== smoke.sh start $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "binary: ${SMOKE_BIN}"
    echo
    "${SMOKE_BIN}"
    RC=$?
    echo
    if [[ $RC -eq 0 ]]; then
        echo "STATUS=PASS"
    else
        echo "STATUS=FAIL rc=${RC}"
        exit $RC
    fi
} 2>&1 | tee "${LOG}"
RC=${PIPESTATUS[0]}
echo "log: ${LOG}"
exit ${RC}
