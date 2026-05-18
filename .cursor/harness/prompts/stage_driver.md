# Stage 6 — Driver layer is tecocc-clean

> Authoritative todo: `.cursor/harness/plan.md` id `driver`:
> "annotate and convert driver/mwpm_decoding.{h,cc}. Decode entry point
> pm::decode_detection_events(...) is now __device__-callable."

Builds on stages 3 + 4 + 5.

## Goal

Make `driver/mwpm_decoding.{h,cc}` tecocc-clean — except the correlated
reweighting `decode_detection_events_to_edges` path which is **out of scope**
for this port (guard it under `#ifndef __TECOCC__`).

Confirm via a unit smoke that `pm::decode_detection_events(mwpm, ...)` can be
called from `__device__` code on a tiny in-SPM `pm::Mwpm`. The smoke does
not need to produce correct results yet — that is stage 7.

## Definition of done

Same shape as stage 3. After commit, `STATUS.json.stages.driver = completed`
and `current_stage = "kernel_glue"`.

Stop with `STAGE_DRIVER_DONE` / `STAGE_DRIVER_BLOCKED: ...`.
