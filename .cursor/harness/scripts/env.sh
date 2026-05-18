#!/usr/bin/env bash
# .cursor/harness/scripts/env.sh
# Source this (not exec) to get a TECO-ready shell:
#   source .cursor/harness/scripts/env.sh
#
# Idempotent. Safe to call multiple times.

if [[ -z "${PYMATCHING_TECO_ENV_SOURCED:-}" ]]; then
    # setvars.sh references LD_LIBRARY_PATH unguarded; disable -u while sourcing.
    if [[ -f /opt/tecoai/setvars.sh ]]; then
        set +u
        # shellcheck disable=SC1091
        source /opt/tecoai/setvars.sh
        set -u 2>/dev/null || true
    else
        echo "env.sh: /opt/tecoai/setvars.sh not found" >&2
        return 1 2>/dev/null || exit 1
    fi

    # cursor-agent lives in the user's local bin which is added by ~/.profile
    # but not by setvars.sh.
    if [[ -d "${HOME}/.local/bin" ]] && [[ ":${PATH}:" != *":${HOME}/.local/bin:"* ]]; then
        export PATH="${HOME}/.local/bin:${PATH}"
    fi

    # Load secrets (CURSOR_API_KEY etc) if present. NEVER commit this file.
    if [[ -f "${HOME}/.cursor/cli-secrets.env" ]]; then
        set +u
        # shellcheck disable=SC1090
        source "${HOME}/.cursor/cli-secrets.env"
        set -u 2>/dev/null || true
    fi

    # Without this every gtest run inflates the exit code via libsdaart leaks.
    export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}"

    # Standard repo locations the harness scripts use.
    export PYMATCHING_REPO="${PYMATCHING_REPO:-/data/application/fujiayu/dev/PyMatching}"
    export PYMATCHING_BUILD_TECO="${PYMATCHING_BUILD_TECO:-${PYMATCHING_REPO}/build-teco}"
    export PYMATCHING_BUILD_CPU="${PYMATCHING_BUILD_CPU:-${PYMATCHING_REPO}/build-cpu}"
    export PYMATCHING_HARNESS="${PYMATCHING_HARNESS:-${PYMATCHING_REPO}/.cursor/harness}"

    # gtest filter used by test_teco.sh (override via env to add/relax).
    export PYMATCHING_TECO_GTEST_FILTER="${PYMATCHING_TECO_GTEST_FILTER:-Teco*:*Teco*:PmDev*:TecoLeaves*:TecoFlooder*:TecoMatcher*}"

    export PYMATCHING_TECO_ENV_SOURCED=1
fi
