# Stage 4 — Flooder layer is tecocc-clean

> Authoritative todo: `.cursor/harness/plan.md` id `flooder`:
> "annotate and convert flooder/detector_node.{h,cc}, flooder/graph.{h,cc},
> flooder/graph_fill_region.{h,cc}, flooder/match.{h,cc},
> flooder/graph_flooder.{h,cc}."

This stage builds **on top of** stage 3. It is only run after
`STATUS.json.stages.leaves.status == "completed"`.

## Goal

Extend the device translation unit so that the flooder `.cc` files compile
through tecocc. Concretely:

- Either grow `teco/kernels/teco_leaves_device.scpp` into
  `teco_flooder_device.scpp` (preferred name, mirroring the layer name) or
  promote it to a per-stage device TU. Match the pattern stage 3 settled on.
- Wire a `pymatching_teco_flooder` CMake target that compiles it and links a
  standalone smoke binary `pymatching_teco_flooder_device.out`.
- Extend `TecoLeaves.*` (or add a `TecoFlooder.*` suite) with a smoke gtest.

## Definition of done

Same shape as stage 3 (`AGENTS.md` §4). After commit, flip
`STATUS.json.stages.flooder` to `completed` and `current_stage` to
`"matcher"`.

## Specific gotchas to anticipate

- `flooder/graph_flooder.cc` uses `radix_heap_queue` which uses
  `std::bit_width` — stage 3 already fixed that, just confirm.
- `flooder/graph_fill_region.h` has `std::vector<RegionEdge>` members; swap to
  `PM_VECTOR_OF(RegionEdge, pm::caps::REGION_EDGES_PER_REGION)` (add the cap
  in `teco/teco_caps.h` if missing).
- `flooder/detector_node.{h,cc}` uses `std::optional<...>` in a few places;
  swap to `PM_OPTIONAL(T)`.
- `flooder/graph.cc` constructs nodes via placement-new style code that may
  trip device — wrap host-only ones under `#ifndef __TECOCC__` and rely on
  the `pm_dev_arena.h` slab.

Stop with `STAGE_FLOODER_DONE` / `STAGE_FLOODER_BLOCKED: ...` as usual.
