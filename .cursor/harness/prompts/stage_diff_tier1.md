# Stage 8 — Tier-1 differential gtest vs CPU

> Authoritative todo: `.cursor/harness/plan.md` id `differential_tier1`:
> "differential gtest vs CPU on the handful of unit cases used by the legacy
> port (line chains, bypass, disjoint pairs, boundary pair, small grid).
> 0 mismatches required."

Builds on stage 7.

## Goal

Port (with attribution) the tier-1 hand-built cases from
`src/pymatching/sparse_blossom/teco_legacy/teco_decoder.test.cc` into
`src/pymatching/sparse_blossom/teco/teco_decoder.test.cc`. For each case,
run both the CPU `pm::decode_detection_events` and the device kernel,
assert `obs_crossed` and `weight` match exactly, and assert the device
status is `SUCCESS`.

## Definition of done

Same shape as stage 3 plus:

- A new gtest suite `TecoTier1.*` with at least 5 cases: line-chain d=3,
  line-chain d=5, bypass, disjoint multi-pair, boundary pair, small grid.
- 0 mismatches and 0 `UNSUPPORTED`.

After commit, `STATUS.json.stages.diff_tier1 = completed` and
`current_stage = "diff_surface"`.

Stop with `STAGE_DIFF_TIER1_DONE` / `STAGE_DIFF_TIER1_BLOCKED: ...`.
