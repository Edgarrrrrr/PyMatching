#!/usr/bin/env bash
# .cursor/harness/scripts/snapshot.sh <tag>
# Snapshot the current working tree (including untracked teco/ files) into
# .cursor/harness/snapshots/<tag>-<timestamp>/ so a stage can be rolled back
# by `cp -a` if needed. Does NOT touch git.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

TAG="${1:?usage: snapshot.sh <tag>}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
DEST="${HARNESS_DIR}/snapshots/${TAG}-${STAMP}"

mkdir -p "${DEST}"
cd "${PYMATCHING_REPO}"

# Save working-tree state of paths the port touches.
PATHS=(
    AGENTS.md
    CMakeLists.txt
    src/pymatching/sparse_blossom
    docs/teco_handoff.md
    docs/teco_sdaa_ai_notes.md
)

for p in "${PATHS[@]}"; do
    if [[ -e "${p}" ]]; then
        mkdir -p "${DEST}/$(dirname "${p}")"
        cp -a "${p}" "${DEST}/${p}"
    fi
done

# Save what HEAD looked like.
git rev-parse HEAD > "${DEST}/HEAD.txt"
git status --short > "${DEST}/status.txt"
git diff HEAD > "${DEST}/diff.patch"

echo "snapshot: ${DEST}"
echo "STATUS=PASS"
