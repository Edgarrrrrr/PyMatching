#!/usr/bin/env bash
# .cursor/harness/scripts/test_cpu_safety.sh
# Configure + build + test the PYMATCHING_ENABLE_TECO=OFF tree to confirm
# the upstream CPU PyMatching behaviour did not regress.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

mkdir -p "${HARNESS_DIR}/logs"
LOG="${HARNESS_DIR}/logs/cpu_safety-$(date -u +%Y%m%dT%H%M%SZ).log"

cd "${PYMATCHING_REPO}"

JOBS="${JOBS:-$(nproc)}"

{
    echo "=== test_cpu_safety.sh start $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "build:  ${PYMATCHING_BUILD_CPU}"
    echo "jobs:   ${JOBS}"
    echo

    if [[ ! -f "${PYMATCHING_BUILD_CPU}/CMakeCache.txt" ]] || \
       [[ "${PYMATCHING_REPO}/CMakeLists.txt" -nt "${PYMATCHING_BUILD_CPU}/CMakeCache.txt" ]]; then
        echo ">>> reconfigure (CPU-only)"
        cmake -S "${PYMATCHING_REPO}" -B "${PYMATCHING_BUILD_CPU}" \
              -DPYMATCHING_ENABLE_TECO=OFF 2>&1 || {
            echo "STATUS=FAIL stage=configure"
            exit 1
        }
    fi

    echo ">>> build (CPU-only)"
    cmake --build "${PYMATCHING_BUILD_CPU}" -j "${JOBS}" --target pymatching_tests 2>&1
    RC=$?
    if [[ $RC -ne 0 ]]; then
        echo "STATUS=FAIL stage=build rc=${RC}"
        exit $RC
    fi

    echo ">>> gtest (CPU-only)"
    env -u LD_PRELOAD ASAN_OPTIONS="${ASAN_OPTIONS}" "${PYMATCHING_BUILD_CPU}/pymatching_tests" \
        --gtest_color=no --gtest_brief=1 2>&1
    RC=$?
    if [[ $RC -eq 0 ]]; then
        echo "STATUS=PASS"
    else
        echo "STATUS=FAIL stage=gtest rc=${RC}"
        exit $RC
    fi
} 2>&1 | tee "${LOG}"
RC=${PIPESTATUS[0]}
echo "log: ${LOG}"
exit ${RC}
