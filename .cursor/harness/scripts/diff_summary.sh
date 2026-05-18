#!/usr/bin/env bash
# .cursor/harness/scripts/diff_summary.sh
# One-shot summary of what has changed since the upstream branch base.
# Used by the run_stage loop to know whether the agent actually did work.

set -uo pipefail

HARNESS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# shellcheck disable=SC1091
source "${HARNESS_DIR}/scripts/env.sh"

cd "${PYMATCHING_REPO}"

BASE_REF="${1:-origin/master}"

echo "=== diff_summary.sh against ${BASE_REF} ==="
echo "branch:        $(git rev-parse --abbrev-ref HEAD)"
echo "head:          $(git rev-parse --short HEAD)"
echo "base merge:    $(git merge-base HEAD ${BASE_REF} 2>/dev/null || echo none)"
echo
echo "--- modified vs HEAD (working tree) ---"
git status --short
echo
echo "--- diffstat vs ${BASE_REF} ---"
git diff --stat "${BASE_REF}" HEAD -- src/pymatching/sparse_blossom 2>/dev/null | tail -50
echo
echo "--- untracked teco/ files ---"
git ls-files --others --exclude-standard src/pymatching/sparse_blossom/teco/ 2>/dev/null
echo
echo "--- harness state ---"
test -f "${HARNESS_DIR}/state/STATUS.json" && cat "${HARNESS_DIR}/state/STATUS.json" || echo "(no STATUS.json yet)"
