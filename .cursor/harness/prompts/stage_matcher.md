# Stage 5 — Matcher + Search layers are tecocc-clean

> Authoritative todo: `.cursor/harness/plan.md` id `matcher`:
> "annotate and convert matcher/alternating_tree.{h,cc}, matcher/mwpm.{h,cc},
> search/* (search_graph, search_detector_node, search_flooder)."

Builds on stages 3 + 4.

## Goal

Bring `matcher/` and `search/` upstream files into the device TU. Add the
matcher entries to the per-layer device TU (or expand the flooder one), wire
a `pymatching_teco_matcher` CMake target, and add a `TecoMatcher.*` smoke
gtest that exercises one alternating-tree edge attach + detach path.

## Definition of done

Same shape as stage 3. After commit, `STATUS.json.stages.matcher = completed`
and `current_stage = "driver"`.

## Gotchas

- `matcher/mwpm.{h,cc}` uses `std::function`-like callback indirection in a
  few places; if you encounter one, prefer guarding via `#ifndef __TECOCC__`
  on the host-only handler.
- `search/search_flooder.{h,cc}` has the largest data-structure footprint;
  cap-tune `teco/teco_caps.h` if `static_assert(sizeof < ...)` triggers.
- This stage is allowed to introduce a new dev-veneer helper if a genuinely
  new pattern shows up (e.g., a tiny `pm::dev::Variant`); document the
  addition in `STATUS.json.stages.matcher.notes`.

Stop with `STAGE_MATCHER_DONE` / `STAGE_MATCHER_BLOCKED: ...`.
