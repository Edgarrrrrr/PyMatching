# Stage 7 — Kernel glue: build pm::Mwpm on device, run real decode

> Authoritative todo: `.cursor/harness/plan.md` id `kernel_glue`:
> "replace the stage-1 placeholder kernel body with: build pm::MatchingGraph
> from the snapshot in device SPM, build a pm::Mwpm wrapping it, call
> pm::decode_detection_events, write the obs_mask / weight result back."

Builds on stages 3-6.

## Goal

Replace the placeholder logic in `teco_decode_kernel.scpp`:

1. On the host side, in `teco_decoder.cc`, serialise the CPU-built
   `pm::MatchingGraph` into the `TecoSnapshot` (CSR offsets, flat edges,
   header). The existing `teco_decoder.cc` does some of this — finish it
   for all surface-code-sized inputs (d<=9).
2. On the device side, in the `__global__` kernel, rebuild a `pm::Mwpm`
   inside device SPM by calling its existing `__device__`-callable
   constructors (now legal after stages 3-6) and feeding the snapshot in.
3. Call `pm::decode_detection_events(mwpm, detection_events, &obs_mask,
   &weight, /*edge_correlations=*/false)`.
4. Copy `obs_mask` + `weight` into `TecoKernelResult` and set status.

## Definition of done

Same shape as stage 3 plus:

- The existing `TecoDecoder.EmptySyndromeReturnsSuccess` continues to pass.
- `TecoDecoder.NonEmptySyndromeIsUnsupportedInStage1` is renamed / replaced
  by a new positive test on a hand-built tiny example (line chain d=3,
  single detection-event pair) producing the correct `obs_mask` and
  `weight`.

After commit, `STATUS.json.stages.kernel_glue = completed` and
`current_stage = "diff_tier1"`.

Stop with `STAGE_KERNEL_GLUE_DONE` / `STAGE_KERNEL_GLUE_BLOCKED: ...`.
