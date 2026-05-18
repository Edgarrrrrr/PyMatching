#!/usr/bin/env bash
# .cursor/harness/scripts/commit_stage.sh <stage>
# Stage-end commit to the local pymatching-teco-port branch. Never pushes.
# Stages only the paths relevant to this port (no build/, no _skbuild/, etc.).

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

STAGE="${1:?usage: commit_stage.sh <stage>}"
STAMP="$(date -u +%Y-%m-%dT%H:%M:%SZ)"

cd "${PYMATCHING_REPO}"

BRANCH="$(git rev-parse --abbrev-ref HEAD)"
if [[ "${BRANCH}" != "pymatching-teco-port" ]]; then
    echo "commit_stage.sh: refusing to commit, branch=${BRANCH} (want pymatching-teco-port)" >&2
    echo "STATUS=FAIL stage=wrong_branch"
    exit 1
fi

# Stage the port-related paths only.
PATHS=(
    AGENTS.md
    CMakeLists.txt
    .cursor/harness
    src/pymatching/sparse_blossom
    docs/teco_handoff.md
    docs/teco_sdaa_ai_notes.md
    docs/teco_cpu_behavior_audit.md
)

ADDED=0
for p in "${PATHS[@]}"; do
    if [[ -e "${p}" ]]; then
        git add -A "${p}" && ADDED=$((ADDED+1)) || true
    fi
done

# Refuse to commit anything outside those paths even if previously staged.
git diff --cached --name-only | while read -r f; do
    keep=0
    for p in "${PATHS[@]}"; do
        case "${f}" in
            ${p}|${p}/*) keep=1; break;;
        esac
    done
    if [[ "${keep}" -eq 0 ]]; then
        echo "commit_stage.sh: unstaging out-of-scope file ${f}" >&2
        git reset -- "${f}" >/dev/null
    fi
done

# Ephemeral harness artifacts and read-only legacy export must not be committed.
git reset -q HEAD -- .cursor/harness/logs .cursor/harness/snapshots 2>/dev/null || true
git reset -q HEAD -- src/pymatching/sparse_blossom/teco_legacy 2>/dev/null || true

if git diff --cached --quiet; then
    echo "commit_stage.sh: no staged changes — nothing to commit"
    echo "STATUS=PASS noop=1"
    exit 0
fi

MSG_FILE="$(mktemp)"
{
    echo "[teco-port stage ${STAGE}] ${STAMP}"
    echo
    echo "Stage: ${STAGE}"
    echo "Harness: $(git rev-parse HEAD 2>/dev/null) -> staged"
    echo
    echo "Staged paths (filtered):"
    git diff --cached --name-only | sed 's/^/  - /'
    echo
    if [[ -f "${HARNESS_DIR}/state/STATUS.json" ]]; then
        echo "STATUS.json snapshot:"
        sed 's/^/  /' "${HARNESS_DIR}/state/STATUS.json"
    fi
} > "${MSG_FILE}"

GIT_COMMIT_ARGS=()
if [[ -z "$(git config user.email 2>/dev/null)" ]]; then
    GIT_COMMIT_ARGS+=(-c "user.email=noreply@teco-port.local")
fi
if [[ -z "$(git config user.name 2>/dev/null)" ]]; then
    GIT_COMMIT_ARGS+=(-c "user.name=PyMatching Teco Harness Agent")
fi

git "${GIT_COMMIT_ARGS[@]}" commit -F "${MSG_FILE}" 1>/dev/null 2>&1
RC=$?
rm -f "${MSG_FILE}"

if [[ ${RC} -ne 0 ]]; then
    echo "commit_stage.sh: git commit failed rc=${RC}" >&2
    echo "STATUS=FAIL stage=git_commit rc=${RC}"
    exit ${RC}
fi

echo "committed: $(git rev-parse --short HEAD) on ${BRANCH}"
echo "STATUS=PASS"
