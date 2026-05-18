# Stage 9 — Surface-code DEM differential bench

> Authoritative todo: `.cursor/harness/plan.md` id `differential_surface_code`:
> "Stim surface-code DEM differential test for d=3,5,7,9 at
> p=1e-3,3e-3,1e-2; 0 mismatches and 0 UNSUPPORTED for every shot."

Builds on stage 8.

## Goal

Add a gtest `TecoDiffSurfaceCode.*` that, for each `(d, p)` in the cross
product `d in {3,5,7,9}`, `p in {1e-3, 3e-3, 1e-2}`:

1. Build a Stim surface-code DEM via `pm::detector_error_model_to_mwpm`.
2. Sample N shots from the DEM (start with N=200 for d=3, scale down for
   d=9 only if runtime exceeds 2 minutes for the whole suite).
3. For each shot, run both CPU `pm::decode_detection_events` and the device
   kernel.
4. Assert exact equality of `obs_crossed` (uint64_t bitmask) and `weight`
   (floating point: exact when both decoders use the same discretisation,
   otherwise within `1e-9` tolerance). Document the chosen tolerance.

If any `(d, p)` combination produces an `UNSUPPORTED` status, the stage is
**not** done. Either bump capacities in `teco/teco_caps.h` (and document why
the new value is safe SPM-wise) or unblock and stop.

## Definition of done

Same shape as stage 3 plus:

- `TecoDiffSurfaceCode.*` exit 0, no mismatches, no UNSUPPORTED.
- An entry in `docs/teco_handoff.md` (or a new `docs/teco_surface_code_bench.md`)
  recording the parameter ranges and pass counts.

After commit, `STATUS.json.stages.diff_surface = completed` and
`current_stage = "done"`. Print `STAGE_DIFF_SURFACE_DONE` and stop.

Optional follow-ups (NOT this stage):
- region shrink + tree pruning (plan stage 11)
- minimal blossom create/shatter (plan stage 12)

Stop with `STAGE_DIFF_SURFACE_DONE` / `STAGE_DIFF_SURFACE_BLOCKED: ...`.
