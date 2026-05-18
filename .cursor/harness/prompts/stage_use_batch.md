# Stage use_batch — Migrate existing differential tests to TecoSession batch API

## Goal

Stage `perf_opt` added a `pm::teco::TecoSession` (commit-once + decode-many)
API that achieves ~1.66 ms/shot at d=7 vs the legacy single-shot wrapper
at ~6.7 ms/shot — a 3.5× speedup. But the existing `TecoTier1.*` and
`TecoDiffSurfaceCode.*` test suites still use `decode_detection_events_single_spe`
(the legacy wrapper), which now pays an extra init kernel launch per shot.

This stage migrates those two test suites to the TecoSession API and adds
wall-clock timing prints so the real device perf is visible across all D
levels.

Backward compat for the legacy wrapper stays in place (anybody else calling
`decode_detection_events_single_spe` still works).

## Required reading

- `AGENTS.md`
- `.cursor/harness/plan.md`
- `docs/teco_handoff.md` § 9 (perf_opt API)
- `docs/teco_surface_code_bench.md` (the existing perf numbers)
- `src/pymatching/sparse_blossom/teco/teco_decoder.h` (TecoSession class)
- `src/pymatching/sparse_blossom/teco/teco_decoder.test.cc` (current tests)

## What you will produce

### 1. Migrate `TecoDiffSurfaceCode.*`

In `run_surface_code_differential(...)`:

- Build the mwpm + sample shots as before.
- Create `auto session = pm::teco::TecoSession::commit(mwpm);` **once** per
  call (so once per (d, p) pair).
- Inside the per-shot loop, replace
  `pm::teco::decode_detection_events_single_spe(mwpm, dets)` with
  `session.decode(dets)`.
- Keep all the same equality assertions against
  `pm::decode_detection_events_for_up_to_64_observables(mwpm, dets, false)`.

Add wall-clock timing around the per-shot loop (NOT the commit):

```cpp
auto t0 = std::chrono::steady_clock::now();
for (size_t si = 0; si < data.shots.size(); si++) {
    // ... session.decode(dets) + cpu decode + assert
}
auto t1 = std::chrono::steady_clock::now();
auto wall_us = std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
std::printf("[BATCH] d=%u p=%.0e shots=%zu wall_us=%lld us_per_shot=%lld\n",
            distance, physical_error_rate, data.shots.size(),
            (long long)wall_us, (long long)(wall_us / data.shots.size()));
```

so each TEST run emits 3 `[BATCH]` lines (one per p value).

### 2. Migrate `TecoTier1.*`

For each tier-1 case, build the mwpm + commit ONE TecoSession + decode each
shot in the inputs list via `session.decode(...)`. Keep all
`expected_obs_mask` / `expected_weight` assertions.

### 3. Do NOT touch the existing single-shot smoke tests

- `TecoDecoder.EmptySyndromeReturnsSuccess`
- `TecoDecoder.NonEmptySyndromeIsUnsupportedInStage1` (now renamed by
  stage 7 to `LineChainD3DecodesCorrectly` — leave alone)
- The kernel standalone smoke binary `pymatching_teco_decode_kernel.out`
- `TecoLeaves.SmokeBinaryRuns`, `TecoFlooder.SmokeBinaryRuns`,
  `TecoMatcher.SmokeBinaryRuns`, `TecoDriver.SmokeBinaryRuns`
- The new `TecoBatchSession.*` suite (already exercises the batch API
  directly; don't merge)

These continue to exercise either the per-shot wrapper or the
layer-by-layer smoke kernels — important for catching regressions in the
wrapper code path.

### 4. Update `docs/teco_surface_code_bench.md`

Append a new section **"Stage use_batch — TecoDiffSurfaceCode on batch API"**
recording the actual `us_per_shot` numbers your run produces for each (d, p)
combination, plus a short paragraph explaining: previous Diff suite used the
legacy wrapper that committed per-shot; this stage migrates to the
commit-once API so the Diff suite numbers now reflect the real device perf.

Include a side-by-side table:

| d | wrapper us/shot (before) | batch us/shot (now) | speedup |
|---|---|---|---|
| 3 | 2420 | (your number) | (ratio) |
| 5 | 3670 | (your number) | (ratio) |
| 7 | 6700 | (your number) | (ratio) |
| 9 | 12390 | (your number) | (ratio) |

(The "before" column comes from the perf_opt rebench I already ran. Use it
verbatim or remeasure if you want.)

## Definition of done

- [ ] `bash .cursor/harness/scripts/build.sh` exits 0.
- [ ] `bash .cursor/harness/scripts/test_teco.sh` exits 0 — same 22 tests
      still pass; equality assertions still hold (correctness unchanged).
- [ ] `bash .cursor/harness/scripts/smoke.sh` exits 0.
- [ ] `bash .cursor/harness/scripts/test_cpu_safety.sh` exits 0.
- [ ] `TecoDiffSurfaceCode.*` test output contains 12 `[BATCH]` lines
      (3 p values × 4 distances), each with `us_per_shot=<n>`.
- [ ] D9 batch line shows `us_per_shot < 6000` (i.e. d=9 batch decoding
      under 6 ms/shot; should be ~3-5 ms based on the perf_opt D7 number).
      If not, dig in — most likely cause is that the migration accidentally
      created a new TecoSession per shot inside the loop instead of once
      per (d, p).
- [ ] `docs/teco_surface_code_bench.md` updated with the table.
- [ ] `.cursor/harness/state/STATUS.json` updated:
      `stages.use_batch = completed` (with `commit_sha` + `completed_at_utc`).
- [ ] `bash .cursor/harness/scripts/commit_stage.sh use_batch` succeeds.

Then print `STAGE_USE_BATCH_DONE` on a single line and stop.

## When to give up

Same 3-failed-cycle rule. Dump diagnostic to
`.cursor/harness/logs/stage-use_batch-blocked.md`, print
`STAGE_USE_BATCH_BLOCKED: <reason>`, stop.

## Anti-checklist

- Do NOT modify the legacy `decode_detection_events_single_spe` API.
- Do NOT remove or weaken any of the existing assertions in `TecoTier1.*`
  or `TecoDiffSurfaceCode.*`.
- Do NOT touch the smoke / per-layer suites listed in section 3.
- Do NOT change algorithm bodies anywhere.
- Do NOT touch `src/pymatching/sparse_blossom/teco_legacy/`.
