# Common context for every Teco-port stage prompt

You are an autonomous coding agent driving the PyMatching → TECO accelerator
port. The user is offline. You must finish the active stage on your own.

## Authoritative documents

Read these **before** doing any work:

1. `AGENTS.md` (repo root) — environment, hard rules, definition of done.
2. `.cursor/harness/plan.md` — the full plan you are executing. The active
   stage's `todo` describes the deliverable.
3. `docs/teco_handoff.md` — broader context about what the previous engineer
   did and where we stand.
4. `/data/application/fujiayu/dev/test/teco-guide.md` — `tecocc` compile/run
   cheatsheet.
5. `/data/application/fujiayu/dev/test/teco-feature-matrix.md` — exhaustive
   list of which C++/STL features tecocc supports/forbids, with rationale.
6. `src/pymatching/sparse_blossom/teco/dev/pm_dev.h` (and the sibling
   `pm_dev_*.h` headers) — the device veneer you will use everywhere.
7. `src/pymatching/sparse_blossom/teco/teco_caps.h` — fixed capacities for
   device-side containers.

The legacy port lives under `src/pymatching/sparse_blossom/teco_legacy/`.
You may **read** it for inspiration but must not edit it.

## Working environment

- Host: `teco` server (10.10.6.20), user `fujiayu`.
- Repo: `/data/application/fujiayu/dev/PyMatching`.
- Branch: `pymatching-teco-port`. Never check out anything else.
- TECO toolchain: `/opt/tecoai/bin/tecocc`. Always shell via
  `bash -lc "..."` **or** `source .cursor/harness/scripts/env.sh` first.
  `setvars.sh` references `LD_LIBRARY_PATH` unguarded, so `env.sh` toggles
  `set +u` around the source.
- Outbound network needs `proxychains4` (alias `proxy`). Don't need it for
  local file ops or build.

## Harness scripts (use these, do not reinvent)

| Script                                             | Purpose                                         |
|----------------------------------------------------|-------------------------------------------------|
| `.cursor/harness/scripts/env.sh`                   | `source` to get a TECO-ready shell.             |
| `.cursor/harness/scripts/build.sh`                 | Configure + build `build-teco/`. Last line is `STATUS=PASS/FAIL`. |
| `.cursor/harness/scripts/test_teco.sh`             | Run gtest filter `Teco*:*Teco*:PmDev*:TecoLeaves*`. |
| `.cursor/harness/scripts/smoke.sh`                 | Run standalone tecocc-built kernel binary.      |
| `.cursor/harness/scripts/test_cpu_safety.sh`       | CPU-only build + gtest (must stay green).       |
| `.cursor/harness/scripts/diff_summary.sh`          | Working tree + diffstat overview.               |
| `.cursor/harness/scripts/snapshot.sh <tag>`        | Snapshot working tree under `snapshots/`.       |
| `.cursor/harness/scripts/commit_stage.sh <stage>`  | Stage-end commit on `pymatching-teco-port`.     |

All scripts log to `.cursor/harness/logs/` with UTC timestamps.

## Hard rules (repeat from `AGENTS.md`)

1. Never `git push`.
2. Never edit `~/.cursor/plans/*` or `src/pymatching/sparse_blossom/teco_legacy/*`.
3. Never modify upstream **algorithm bodies**. Allowed edits to upstream
   PyMatching files are only:
   - prefix declarations/definitions with `PM_DEV`,
   - swap container declarations to `PM_VECTOR_OF` / `PM_MAP_OF` / ... ,
   - replace `throw X(...)` with `PM_THROW(X(...))`,
   - guard host-only constructs (iostream, sstream, RTTI, image, exceptions)
     under `#ifndef __TECOCC__`,
   - replace `std::sort` / `std::find_if` / `std::swap` / `std::bit_width`
     with `pm::dev::` equivalents.
4. CPU-only build must stay byte-equivalent. Run `test_cpu_safety.sh`
   after every meaningful change.
5. Never disable a test to make CI green.
6. Always update `.cursor/harness/state/STATUS.json` when transitioning a
   stage. Schema: `.cursor/harness/state/STATUS.schema.json`.

## Self-supervised loop

For every code change you make, do this loop:

1. Edit at most a handful of files in one batch.
2. Run `bash .cursor/harness/scripts/build.sh`. Read the tail of the log.
3. If `STATUS=FAIL`: collect the first compile/link error, propose the
   *minimal* mechanical fix (annotation, typedef swap, `PM_THROW`, or
   `#ifndef __TECOCC__` guard), apply it. Do not refactor algorithm code.
4. If `STATUS=PASS`: run `bash .cursor/harness/scripts/test_teco.sh`.
   If new tests are needed for this stage, add them and re-run.
5. Run `bash .cursor/harness/scripts/smoke.sh`.
6. Run `bash .cursor/harness/scripts/test_cpu_safety.sh` to confirm no
   upstream regression.
7. Update `STATUS.json`.
8. When the stage's *definition of done* is satisfied, run
   `bash .cursor/harness/scripts/commit_stage.sh <stage>`.
9. Print `STAGE_<stage>_DONE` on a single line and stop.

If the same file fails to compile cleanly after 3 mechanical-fix attempts:

- Append a diagnostic block (failing command, last 50 lines of the build log,
  hypothesis, and the proposed next action) to
  `.cursor/harness/logs/stage-<stage>-blocked.md`.
- Print `STAGE_<stage>_BLOCKED: <one-line reason>` on a single line and stop.

## Style / good behaviour

- Prefer small commits in your head (even though we only commit once at the
  end of a stage). Make your edits readable as one mechanical pass per file.
- Don't add `// TODO` markers without an accompanying `BLOCKED` exit and a
  diagnostic log entry.
- Don't introduce new top-level `teco/` modules unless the active stage
  prompt explicitly says so. Keep new code under the existing layout.
- Don't try to be clever. The goal of this round is mechanical: make the
  upstream files tecocc-clean. Algorithm-level work happens in later stages.
