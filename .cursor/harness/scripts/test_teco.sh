#!/usr/bin/env bash
# .cursor/harness/scripts/test_teco.sh
# Run the Teco gtest filter against build-teco/pymatching_tests.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

mkdir -p "${HARNESS_DIR}/logs"
LOG="${HARNESS_DIR}/logs/test_teco-$(date -u +%Y%m%dT%H%M%SZ).log"

TEST_BIN="${PYMATCHING_BUILD_TECO}/pymatching_tests"
if [[ ! -x "${TEST_BIN}" ]]; then
    echo "test_teco.sh: ${TEST_BIN} missing; run build.sh first" >&2
    echo "STATUS=FAIL stage=missing_binary"
    exit 1
fi

FILTER="${1:-${PYMATCHING_TECO_GTEST_FILTER}}"

{
    echo "=== test_teco.sh start $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "binary: ${TEST_BIN}"
    echo "filter: ${FILTER}"
    echo
    # proxychains / other wrappers in LD_PRELOAD break ASan ("runtime does
    # not come first"); tests hit the local build-teco tree, not the network.
    env -u LD_PRELOAD ASAN_OPTIONS="${ASAN_OPTIONS}" "${TEST_BIN}" \
        --gtest_filter="${FILTER}" --gtest_color=no 2>&1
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
