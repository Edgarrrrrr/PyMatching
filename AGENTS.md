# AGENTS.md — PyMatching Teco Port

You are a coding agent working on the in-place port of PyMatching's CPU
sparse-blossom decoder to the TECO accelerator (single SPE, `__device__`
annotations on upstream files). Read this file at the top of every session.

The authoritative plan is mirrored at `.cursor/harness/plan.md` (master copy
lives in `~/.cursor/plans/pymatching_teco_port_plan_3d135f8f.plan.md` and must
NOT be edited from agents). Stage prompts live under `.cursor/harness/prompts/`.

---

## 1. Environment (mandatory)

The TECO toolchain is only on `PATH` after sourcing `/opt/tecoai/setvars.sh`.
Every shell command that touches the build MUST be invoked with either:

```bash
bash -lc "..."                                      # loads ~/.bashrc which sources setvars.sh
source .cursor/harness/scripts/env.sh && ...        # explicit, for sub-shells
```

Never run gtest binaries without `ASAN_OPTIONS=detect_leaks=0` — `libsdaart`
reports leaks on process exit even when all tests pass, which inflates the
exit code to non-zero.

---

## 2. Build / test entry points (do not invent your own)

| Action                                            | Script |
|---------------------------------------------------|--------|
| Source TECO env                                   | `.cursor/harness/scripts/env.sh` |
| Configure + build the `PYMATCHING_ENABLE_TECO=ON` tree | `.cursor/harness/scripts/build.sh` |
| Run the Teco gtest filter                         | `.cursor/harness/scripts/test_teco.sh` |
| Run the standalone tecocc smoke binary            | `.cursor/harness/scripts/smoke.sh` |
| Build + test the CPU-only `PYMATCHING_ENABLE_TECO=OFF` tree (no regression) | `.cursor/harness/scripts/test_cpu_safety.sh` |
| Diff summary against `pymatching-teco-port`       | `.cursor/harness/scripts/diff_summary.sh` |
| Snapshot working tree before a risky change       | `.cursor/harness/scripts/snapshot.sh <tag>` |
| Stage-end commit (local branch only, no push)     | `.cursor/harness/scripts/commit_stage.sh <stage>` |

All scripts print a `STATUS=PASS` / `STATUS=FAIL` line on the last line. Parse
that, do not parse free-form gtest output for pass/fail.

---

## 3. Hard rules

1. **Never `git push`.** All commits stay local on branch `pymatching-teco-port`.
2. **Never edit files under `~/.cursor/plans/`.** Treat them as read-only.
3. **Never edit `src/pymatching/sparse_blossom/teco_legacy/`.** It is archived; lifting
   from it is fine, modifying it is not.
4. **Never modify upstream algorithm bodies** (the `.cc` content inside functions).
   Allowed kinds of edits to upstream PyMatching files:
   - prefix declarations/definitions with `PM_DEV`,
   - swap container declarations to `PM_VECTOR_OF` / `PM_MAP_OF` / `PM_SET_OF` /
     `PM_UMAP_OF` / `PM_OPTIONAL` from `teco/dev/pm_dev.h`,
   - replace `throw X(...)` with `PM_THROW(X(...))`,
   - guard host-only constructs (iostream, sstream, RTTI, image, exceptions)
     under `#ifndef __TECOCC__`,
   - replace `std::sort` / `std::find_if` / `std::swap` / `std::bit_width` with
     `pm::dev::` equivalents at the call site.
5. **Never disable a test** to make CI green. If a test must change, justify in
   the stage log and add a stricter replacement.
6. **CPU-only build must stay byte-equivalent in behaviour.** After every change,
   `test_cpu_safety.sh` must pass.
7. **Always update `.cursor/harness/state/STATUS.json`** when transitioning a
   stage. Use the schema in `.cursor/harness/state/STATUS.schema.json`.
8. **Always use the harness scripts** for build/test. If a script is wrong, fix
   it; do not bypass it.
9. **Do not commit `build-teco/`, `build/`, `_skbuild/`, `__pycache__`, or any
   binary artifact.** They are gitignored.
10. **Do not run anything that requires the internet outside the proxychains
    wrapper.** `cursor-agent` and `git fetch` need `proxychains4` (alias `proxy`
    in `~/.bashrc`).

---

## 4. Definition of done (per stage)

A stage is complete only when ALL of the following hold:

- [ ] `.cursor/harness/scripts/build.sh` exits 0.
- [ ] `.cursor/harness/scripts/test_teco.sh` exits 0 with no skipped Teco tests.
- [ ] `.cursor/harness/scripts/smoke.sh` exits 0 (standalone `pymatching_teco_decode_kernel.out`
      prints `PASS`).
- [ ] `.cursor/harness/scripts/test_cpu_safety.sh` exits 0.
- [ ] At least one new or extended gtest in `teco/` covers the new behaviour.
- [ ] `.cursor/harness/state/STATUS.json` reflects the new stage status.
- [ ] `.cursor/harness/scripts/commit_stage.sh <stage>` succeeds.

Then the agent prints `STAGE_<name>_DONE` on a line by itself and stops.

If blocked for more than 3 consecutive failed build/test cycles on the same
file, dump diagnostic context into `.cursor/harness/logs/<stage>-blocked.md`
and print `STAGE_<name>_BLOCKED: <one-line reason>` and stop.

---

## 5. Reference files (read in this order)

| Priority | Path                                                                                            |
|----------|-------------------------------------------------------------------------------------------------|
| 1        | `AGENTS.md` (this file)                                                                         |
| 2        | `.cursor/harness/plan.md` (mirror of plan B; authoritative)                                     |
| 3        | `.cursor/harness/prompts/_common.md` (shared agent context)                                     |
| 4        | `.cursor/harness/prompts/stage_<current>.md` (the active stage spec)                            |
| 5        | `docs/teco_handoff.md` (broader port context)                                                   |
| 6        | `/data/application/fujiayu/dev/test/teco-guide.md` (tecocc compile/run cheatsheet)              |
| 7        | `/data/application/fujiayu/dev/test/teco-feature-matrix.md` (what tecocc supports/forbids)      |
| 8        | `src/pymatching/sparse_blossom/teco/dev/pm_dev.h` (and other `dev/pm_dev_*.h` headers)          |
| 9        | `docs/teco_sdaa_ai_notes.md` (SDAA SDK rules distilled from the PDF)                            |

---

## 6. Git discipline

- Working branch: `pymatching-teco-port`. Never check out another branch from
  the harness loop without an explicit instruction.
- Commits inside the harness loop use the `commit_stage.sh` script, which
  prefixes the message with `[teco-port stage X]` and includes the harness
  invocation timestamp.
- If a commit hook (clang-format, ruff) rewrites files, re-stage and amend the
  same commit (this is the one allowed amend case per session).
- Untracked files outside `src/pymatching/sparse_blossom/teco/`,
  `docs/teco_*.md`, `CMakeLists.txt`, and the upstream files listed in the
  active stage prompt must NOT be staged.

---

## 7. Common shell snippets

```bash
source .cursor/harness/scripts/env.sh
.cursor/harness/scripts/build.sh
.cursor/harness/scripts/test_teco.sh
.cursor/harness/scripts/smoke.sh
.cursor/harness/scripts/test_cpu_safety.sh
.cursor/harness/scripts/commit_stage.sh leaves
```

```bash
# Quick filter for a single gtest while iterating
source .cursor/harness/scripts/env.sh
cd build-teco && ASAN_OPTIONS=detect_leaks=0 \
  ./pymatching_tests --gtest_filter='TecoLeaves.*' --gtest_brief=1
```

If `build-teco/` is missing the tecocc-built object, delete it and rerun
`build.sh` — CMake caches the previous configure tree and may keep using a
stale clang++ path.
