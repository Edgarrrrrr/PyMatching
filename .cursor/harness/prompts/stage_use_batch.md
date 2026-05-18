# Stage use_batch — Migrate existing differential tests to the batch API

## Why

Stage `perf_opt` (commit `7d9e579f`) introduced `pm::teco::TecoSession` — a
commit-once, decode-many lifecycle. But existing
`TecoDiffSurfaceCode.D{3,5,7,9}` and `TecoTier1.*` tests still call the
legacy per-shot wrapper `pm::teco::decode_detection_events_single_spe(...)`,
which now does **`commit + decode + destroy` on every shot** — 2 kernel
launches and 5 sdaaMalloc/Free pairs per shot. That regressed wrapper-path
timings by ~15-220% (D7 5.84 → 6.70 ms/shot; D9 11.56 → 12.39 ms/shot).

Switching the existing per-shot loops to `TecoSession::commit` once per
`(d, p)` and `session.decode(dets)` for each shot will:

1. Cut the existing test runtime substantially (target: D9 < 5 ms/shot, full
   `TecoDiffSurfaceCode.*` under 4 s vs the current ~15 s).
2. Demonstrate the real end-to-end performance of the device decoder on
   the existing differential checks (which is what most users will look at).

## What you will produce

### 1. Migrate `TecoDiffSurfaceCode.*`

In `src/pymatching/sparse_blossom/teco/teco_decoder.test.cc`, the helper
`run_surface_code_differential(d, p, num_shots, seed)` currently does:

```cpp
for (size_t si = 0; si < data.shots.size(); si++) {
    auto teco_result = pm::teco::decode_detection_events_single_spe(mwpm, dets);
    auto cpu_result  = pm::decode_detection_events_for_up_to_64_observables(mwpm, dets, false);
    // assert equality...
}
```

Change it to commit once **before** the loop and call `session.decode(dets)`
inside the loop:

```cpp
auto session = pm::teco::TecoSession::commit(mwpm);
for (size_t si = 0; si < data.shots.size(); si++) {
    auto teco_result = session.decode(dets);
    auto cpu_result  = pm::decode_detection_events_for_up_to_64_observables(mwpm, dets, false);
    // assert equality...
}
```

Wrap the per-(d,p) loop in a wall-time measurement using
`std::chrono::steady_clock`, and at the end of each
`TecoDiffSurfaceCode.D{3,5,7,9}` test print one line per `p`:

```
[BATCH-DIFF] d=9 p=1.000000e-02 shots=200 wall_ms=X.X us_per_shot=Y
```

### 2. Migrate `TecoTier1.*`

The tier-1 helper that drives each hand-built case also calls the
single-shot wrapper. Migrate it the same way: commit once per case, decode
the (typically 1-shot) detection events through `session.decode(...)`.
Don't print timing for tier-1 (the cases are too small for the numbers to
mean anything).

### 3. Keep `TecoBatchSession.*` and `TecoDecoder.*` as-is

`TecoBatchSession.*` already uses the batch API.
`TecoDecoder.{EmptySyndromeReturnsSuccess, NonEmptySyndromeIsUnsupportedInStage1,
LineChainD3DecodesCorrectly}` test the **wrapper**, not the batch path — leave
them on the wrapper so we keep coverage on both APIs.

### 4. Update `docs/teco_surface_code_bench.md`

Add a new table under the existing "Stage perf_opt" section:

```
### Stage use_batch — TecoDiffSurfaceCode migrated to batch API

| Distance | Old wrapper ms/shot | New batch ms/shot | Speedup |
|----:|----:|----:|----:|
| 3 | 2.42 | <Y> | <X×> |
| 5 | 3.67 | <Y> | <X×> |
| 7 | 6.70 | <Y> | <X×> |
| 9 | 12.39 | <Y> | <X×> |

Whole TecoDiffSurfaceCode suite wall-time: old ~15 s → new <Y> s.
```

Fill in the `<Y>` and `<X>` values from the actual `[BATCH-DIFF]` output of
your final test run.

### 5. Update `STATUS.json`

Add a `use_batch` entry after `perf_opt`:

```json
"use_batch": {
    "status": "completed",
    "completed_at_utc": "<utc-now>",
    "commit_sha": "<filled-by-commit_stage>",
    "notes": "TecoDiffSurfaceCode.D{3,5,7,9} + TecoTier1.* migrated from single-shot wrapper to TecoSession batch API; D9 <Y> ms/shot (vs 12.39); suite <Y>s"
}
```

Keep `current_stage = "done"`.

## Definition of done

- [ ] `bash .cursor/harness/scripts/build.sh` → STATUS=PASS
- [ ] `bash .cursor/harness/scripts/test_teco.sh` → STATUS=PASS, 22 tests
      (no count change), every TecoDiffSurfaceCode test still passes
      differentially vs CPU (0 mismatches), `[BATCH-DIFF]` lines visible in
      stdout
- [ ] `bash .cursor/harness/scripts/smoke.sh` → STATUS=PASS
- [ ] `bash .cursor/harness/scripts/test_cpu_safety.sh` → STATUS=PASS
- [ ] `TecoDiffSurfaceCode.D9` (200 shots × 3 p = 600 decodes) walltime
      drops below 4000 ms (was 7432 ms). Target: under 3000 ms.
- [ ] `docs/teco_surface_code_bench.md` updated.
- [ ] `bash .cursor/harness/scripts/commit_stage.sh use_batch` succeeds.

Then print `STAGE_USE_BATCH_DONE` on a single line and stop.

## When to give up

If 3 build/test cycles in a row fail or any TecoDiffSurfaceCode test starts
mismatching CPU after migration, dump diagnostic into
`.cursor/harness/logs/stage-use_batch-blocked.md` and print
`STAGE_USE_BATCH_BLOCKED: <one-line reason>`.

## Anti-checklist

- Do NOT touch the algorithm code in `flooder/` / `matcher/` / `search/` /
  `driver/`. This is a test-side migration.
- Do NOT touch `teco_decoder.cc` / `teco_decoder.h` / `teco_host_runtime.scpp`
  / `teco_decode_kernel.scpp` / `pm_dev_arena.h`. Those are the perf_opt
  delivery; this stage only consumes the existing batch API.
- Do NOT remove the `TecoDecoder.LineChainD3DecodesCorrectly` test (it
  proves the wrapper still works on a real graph).
- Do NOT change `TecoBatchSession.*` (already uses batch API).
