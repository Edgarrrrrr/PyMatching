# Teco Port Harness

Driver loop for handing each stage of the PyMatching → TECO port to
`cursor-agent --print` and verifying the result. Designed for unattended
runs on the teco server when the SSH link is flaky.

## Layout

```
.cursor/harness/
├── README.md                  this file
├── plan.md                    mirror of ~/.cursor/plans/pymatching_teco_port_plan_3d135f8f.plan.md
├── prompts/
│   ├── _common.md             shared agent context, hard rules
│   ├── stage_leaves.md        stage 3 (in_progress)
│   ├── stage_flooder.md       stage 4
│   ├── stage_matcher.md       stage 5
│   ├── stage_driver.md        stage 6
│   ├── stage_kernel_glue.md   stage 7
│   ├── stage_diff_tier1.md    stage 8
│   └── stage_diff_surface.md  stage 9
├── scripts/
│   ├── env.sh                 source for a TECO-ready shell
│   ├── build.sh               configure + build build-teco/
│   ├── test_teco.sh           run Teco gtest filter
│   ├── smoke.sh               run standalone tecocc kernel binary
│   ├── test_cpu_safety.sh     CPU-only build + gtest (no regression)
│   ├── diff_summary.sh        working tree + diffstat overview
│   ├── snapshot.sh <tag>      snapshot working tree under snapshots/
│   ├── commit_stage.sh <s>    stage-end commit on pymatching-teco-port
│   └── run_stage.sh <s>       drive cursor-agent for one stage
├── state/
│   ├── STATUS.schema.json     schema reference
│   └── STATUS.json            current progress
├── logs/                      timestamped UTC logs from every script run
└── snapshots/                 pre-stage working-tree snapshots
```

The repo root also has `AGENTS.md` which `cursor-agent` reads automatically;
it pins the hard rules.

## Prerequisites (one-time)

1. TECO toolchain at `/opt/tecoai/bin/tecocc` (already in place).
2. `cursor-agent` at `~/.local/bin/cursor-agent` (already in place,
   version 2026.05.16-0338208 as of this writing).
3. **Auth**: `cursor-agent` must be logged in. Two options:
   - Export `CURSOR_API_KEY` in the calling shell, **or**
   - Run `proxychains4 cursor-agent login` interactively inside the
     `agent` tmux window.
4. Local clash proxy on `127.0.0.1:7891` (socks5) / `127.0.0.1:7899` (http)
   for outbound traffic to `*.cursor.com`. `proxychains4` wraps this.
5. tmux session named `agent` already exists; we will use it for
   `cursor-agent --print` runs so an SSH drop doesn't kill them.

## Running one stage

```bash
ssh teco
tmux attach -t agent     # or `tmux new -s agent` if it died
cd /data/application/fujiayu/dev/PyMatching

# headless mode, default model from the cursor-agent account
bash .cursor/harness/scripts/run_stage.sh leaves
```

Override the model:

```bash
bash .cursor/harness/scripts/run_stage.sh leaves sonnet-4-thinking
# or set once for the shell:
export PYMATCHING_TECO_MODEL=gpt-5
bash .cursor/harness/scripts/run_stage.sh leaves
```

`run_stage.sh` will:

1. Take a working-tree snapshot under `snapshots/pre-<stage>-<ts>/`.
2. Concatenate `prompts/_common.md` + `prompts/stage_<stage>.md` and feed
   it to `proxychains4 cursor-agent --print --force --trust ...`.
3. Stream the agent's output to both stdout and
   `logs/stage-<stage>-<ts>.log`.
4. On agent exit, print the current `state/STATUS.json`.

Watch for one of these terminator lines from the agent:

- `STAGE_<NAME>_DONE` — agent finished this stage cleanly.
- `STAGE_<NAME>_BLOCKED: <reason>` — agent gave up after 3 failed cycles;
  see `logs/stage-<stage>-blocked.md` for diagnostics.

## When SSH drops

Because the agent runs inside `tmux agent`, the run continues. From a new
shell:

```bash
ssh teco
tmux attach -t agent     # rejoin the live cursor-agent session
# or
tail -F /data/application/fujiayu/dev/PyMatching/.cursor/harness/logs/stage-leaves-*.log
```

## Manual verification (any time)

```bash
cd /data/application/fujiayu/dev/PyMatching
source .cursor/harness/scripts/env.sh
bash .cursor/harness/scripts/build.sh
bash .cursor/harness/scripts/test_teco.sh
bash .cursor/harness/scripts/smoke.sh
bash .cursor/harness/scripts/test_cpu_safety.sh
bash .cursor/harness/scripts/diff_summary.sh
cat .cursor/harness/state/STATUS.json
```

Each `*.sh` ends with a `STATUS=PASS` or `STATUS=FAIL ...` line you can grep.

## Stage flow (canonical order)

```
leaves -> flooder -> matcher -> driver -> kernel_glue -> diff_tier1 -> diff_surface
```

Each stage is a separate `run_stage.sh` invocation. The agent must end the
previous one before you start the next.

## Resetting

If a stage went sideways:

```bash
# 1. inspect the snapshot
ls .cursor/harness/snapshots/ | tail -5

# 2. roll back: cp -a from a pre-<stage>-<ts>/ tree, then 'git checkout' for tracked files

# 3. wipe build to force a full reconfigure
rm -rf build-teco
```

`build-teco/` is gitignored, free to rm anytime.

## Editing the harness itself

OK to edit anything in `.cursor/harness/`. After editing `_common.md` or a
stage prompt, you don't need to restart anything — the next `run_stage.sh`
invocation re-reads them.

Do **not** edit `~/.cursor/plans/pymatching_teco_port_plan_3d135f8f.plan.md`
(the authoritative source). Edit `.cursor/harness/plan.md` only if the
upstream plan file changed; re-sync via:

```bash
cp ~/.cursor/plans/pymatching_teco_port_plan_3d135f8f.plan.md \
   .cursor/harness/plan.md
```
