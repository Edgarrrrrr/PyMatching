#!/usr/bin/env bash
# .cursor/harness/scripts/build.sh
# Configure (if needed) + build the PYMATCHING_ENABLE_TECO=ON tree.
# Writes a single STATUS=PASS / STATUS=FAIL line at the end.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

cd "${PYMATCHING_REPO}"

LOG="${HARNESS_DIR}/logs/build-$(date -u +%Y%m%dT%H%M%SZ).log"
mkdir -p "${HARNESS_DIR}/logs"

# Targets to build by default. Override via $1 (comma-separated list).
# Note: pymatching_teco_kernel is the CMake custom target that produces the
# standalone tecocc-built kernel binary (pymatching_teco_decode_kernel.out).
DEFAULT_TARGETS="pymatching_tests,pymatching_teco_kernel,pymatching_teco_leaves,pymatching_teco_flooder,pymatching_teco_runtime"
TARGETS_CSV="${1:-${DEFAULT_TARGETS}}"
IFS=',' read -r -a TARGETS <<< "${TARGETS_CSV}"

JOBS="${JOBS:-$(nproc)}"

{
    echo "=== build.sh start $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
    echo "repo:      ${PYMATCHING_REPO}"
    echo "build:     ${PYMATCHING_BUILD_TECO}"
    echo "targets:   ${TARGETS[*]}"
    echo "jobs:      ${JOBS}"
    echo "sdaa:      ${SDAA_HOME}"
    echo "tecocc:    $(command -v tecocc 2>/dev/null || echo MISSING)"
    echo

    # Reconfigure if CMakeCache.txt is missing or stale (older than CMakeLists.txt).
    # Stale cache often pins a wrong clang++ path or wrong -L line.
    if [[ ! -f "${PYMATCHING_BUILD_TECO}/CMakeCache.txt" ]] || \
       [[ "${PYMATCHING_REPO}/CMakeLists.txt" -nt "${PYMATCHING_BUILD_TECO}/CMakeCache.txt" ]]; then
        echo ">>> reconfigure"
        cmake -S "${PYMATCHING_REPO}" -B "${PYMATCHING_BUILD_TECO}" \
              -DPYMATCHING_ENABLE_TECO=ON 2>&1 || {
            echo "STATUS=FAIL stage=configure"
            exit 1
        }
    fi

    echo ">>> build"
    cmake --build "${PYMATCHING_BUILD_TECO}" -j "${JOBS}" \
          --target "${TARGETS[@]}" 2>&1
    RC=$?
    echo
    if [[ $RC -eq 0 ]]; then
        echo "STATUS=PASS"
    else
        echo "STATUS=FAIL stage=build rc=${RC}"
        exit $RC
    fi
} 2>&1 | tee "${LOG}"
RC=${PIPESTATUS[0]}
echo "log: ${LOG}"
exit ${RC}
