# PyMatching Teco Port — Handoff for Continuation

This document is for the next engineer or model continuing the **Teco Behavior Parity** work: bringing `src/pymatching/sparse_blossom/teco/` from a directory-mirrored, subset-correct implementation toward **behavioral equivalence** with the CPU sparse blossom stack under `src/pymatching/sparse_blossom/`.

Do **not** edit the plan file under `.cursor/plans/` unless the user explicitly asks. The authoritative plan text lives there; this handoff summarizes it and records repo state.

---

## 1. North star

- **In scope (behavior parity round):** tracker semantics (`cyclic`, `radix_heap_queue`, `QueuedEventTracker`, `FloodCheckEvent`), `MwpmEvent` variants, full `AlternatingTree` + `Mwpm` event handling (blossom create/shatter/match/boundary/self-hit), `GraphFlooder`-equivalent region logic on flat data, then **driver** split from `teco_decoder.cc`.
- **Out of scope for this round** (explicitly deferred): full `SearchFlooder` shortest-path expansion for decode-to-edges, >64 observables via vector buffers, correlated reweighting / active implied weights, multi-SPE.

Success is measured by: expanded **Teco-side unit tests** mirroring CPU tests where possible, **no regression** on existing Teco filters, **`PARITY.md` status** upgraded from `facade`/`partial` to `implemented` where true, and **stable `tecocc` builds** with SPM/stack within limits.

---

## 2. Where things live

| Area | Path |
|------|------|
| Teco device + host adapter | [`src/pymatching/sparse_blossom/teco/`](src/pymatching/sparse_blossom/teco/) |
| CPU reference (sparse blossom) | [`src/pymatching/sparse_blossom/`](src/pymatching/sparse_blossom/) |
| Parity map (keep updated each phase) | [`src/pymatching/sparse_blossom/teco/PARITY.md`](../src/pymatching/sparse_blossom/teco/PARITY.md) |
| Teco README / offload boundary | [`src/pymatching/sparse_blossom/teco/README.md`](../src/pymatching/sparse_blossom/teco/README.md) |
| SDAA / Teco notes (PDF distilled) | [`docs/teco_sdaa_ai_notes.md`](teco_sdaa_ai_notes.md) |
| CMake Teco gate | [`CMakeLists.txt`](../CMakeLists.txt) — `option(PYMATCHING_ENABLE_TECO ...)`, `tecocc` custom command for `teco_runtime.o` |
| Kernel umbrella include | [`teco_kernel_core.h`](../src/pymatching/sparse_blossom/teco/teco_kernel_core.h) |
| C ABI for host↔device | [`teco_runtime_api.h`](../src/pymatching/sparse_blossom/teco/teco_runtime_api.h) |
| Main C++ tests | [`teco_decoder.test.cc`](../src/pymatching/sparse_blossom/teco/teco_decoder.test.cc), [`mwpm_decoding.test.cc`](../src/pymatching/sparse_blossom/driver/mwpm_decoding.test.cc) |
| CPU decode entry | [`driver/mwpm_decoding.cc`](../src/pymatching/sparse_blossom/driver/mwpm_decoding.cc) |

**Include policy:** new Teco implementation code should include **canonical subtree headers** (e.g. `teco/interop/teco_types.h`, `teco/timeline/teco_timeline.h`). Top-level `teco/teco_*.h` files are **compatibility wrappers** only; do not grow new logic there unless migrating off wrappers in Phase 5.

---

## 3. Plan and todos (do not recreate todos in Cursor)

The approved plan is **`Teco Behavior Parity`** (file: `.cursor/plans/teco_behavior_parity_edae89f2.plan.md` — path may vary slightly by machine).

Phases (in order):

1. **Phase 0 — CPU semantics audit (readonly):** produce `docs/teco_cpu_behavior_audit.md` with per-file behavior contracts for the CPU headers listed in the plan. **As of this handoff, that file is not present in the tree** — treat creating it as the **first blocking deliverable** for Phase 0 completion (either paste a prior subagent markdown body or re-run an `explore` subagent with the plan’s file list).
2. **Phase 1 — Tracker:** real `cyclic` ordering + `widen_from_nearby_reference`, real radix-heap bucket structure, full `QueuedEventTracker` FSM, `FloodCheckEvent` tagged POD (indices not pointers on device).
3. **Phase 2 — Interop:** tagged `MwpmEvent`, `CompressedEdge::MergedWith`, richer `Match`, `GraphFillRegion` helpers consolidated from `interop/teco_state.h`.
4. **Phase 3 — Matcher:** full `AlternatingTree` + `Mwpm` parity; mirror [`matcher/mwpm.test.cc`](../src/pymatching/sparse_blossom/matcher/mwpm.test.cc) except correlated decoding.
5. **Phase 4 — Flooder:** `TecoGraphFlooder` state object; stitch/wrapped radius; timeline becomes thin shell over flooder+matcher loop.
6. **Phase 5 — Driver:** split `teco_decoder.cc` into `driver/teco_graph_snapshot.{h,cc}`, `driver/teco_mwpm_decoding.{h,cc}`, `driver/teco_support_policy.h`; remove top-level wrappers if nothing external depends on them; refresh `CMakeLists.txt` `DEPENDS` for `tecocc`.

**Per-phase subagent protocol (from plan):**

- **Before** each implementation phase: one **readonly `explore`** subagent — deep read of the CPU files touched that phase; output a short **invariant checklist** (N bullets) for tests.
- **After** each implementation phase: one **readonly `generalPurpose`** review subagent — diff Teco vs CPU for that phase’s directories only; produce follow-ups; implement fixes before closing the phase.

---

## 4. Build and test (copy-paste)

Prerequisites:

- `tecocc` on `PATH` (e.g. `/opt/tecoai/bin/tecocc`); `SDAA_HOME` / vendor env as required by your site.
- CMake configure with Teco on, e.g. existing tree `build-teco/` or:

```bash
cd /data/application/fujiayu/dev/PyMatching
cmake -S . -B build-teco -DPYMATCHING_ENABLE_TECO=ON
cmake --build build-teco --target pymatching_tests -j$(nproc)
```

**Primary regression filter (Teco + offload):**

```bash
ASAN_OPTIONS=detect_leaks=0 build-teco/pymatching_tests \
  --gtest_filter='TecoDecoder.*:MwpmDecoding.Teco*'
```

Use `ASAN_OPTIONS=detect_leaks=0` because **`libsdaart` reports LeakSanitizer leaks** on process exit even when all tests pass; without disabling leak detection the process **exit code can be non-zero** despite `[  PASSED  ]`.

**CPU-only safety build** (must stay green after each phase):

```bash
cmake -S . -B build-cpu -DPYMATCHING_ENABLE_TECO=OFF
cmake --build build-cpu --target pymatching_tests -j$(nproc)
```

**Plan gates (each phase):** build `pymatching_tests`, run the Teco filter above, run any **new** `--gtest_filter=...` for that phase, run the three `TecoDifferentialBench*` tests and assert `teco_success_count` does not drop and `teco_unsupported_count` does not rise vs baseline, update `PARITY.md` + README support bullets.

---

## 5. Device constraints (read before growing structures)

- **No STL, exceptions, or arbitrary heap** in headers compiled by `tecocc` for the device path.
- **Fixed capacities** in [`interop/teco_types.h`](../src/pymatching/sparse_blossom/teco/interop/teco_types.h) (e.g. max nodes, max flood events, max region edges). **SPM / stack overflow** has historically caused `SDAA_ERROR_ILLEGAL_ADDRESS`; shrinking capacities is a valid mitigation but may hide bugs — prefer algorithmic fixes + measured stack.
- **Negative weights on device:** prelude/postlude for logical decode may be applied on the **host** in [`teco_decoder.cc`](../src/pymatching/sparse_blossom/teco/teco_decoder.cc); kernel may see an absolute-weight graph. Keep host/device contract documented when changing.

---

## 6. CPU reference — time and queue discipline (cheat sheet)

These invariants are central; mistakes here break dequeue and radius math.

| Concept | CPU | Teco direction |
|---------|-----|------------------|
| Cyclic event key | `cyclic_time_int` = `cyclic<uint32_t>` | Same modular order; implement `HALF`, comparators, `widen_from_nearby_reference` |
| Timeline “now” | `cumulative_time_int` (`int64_t`), `radix_heap_queue::cur_time` | Single authoritative lifted time on device |
| Bridge | `cyclic_time_int::widen_from_nearby_reference(cumulative_time_int)` | Must match CPU when refilling buckets after dequeue |
| Stale suppression | `QueuedEventTracker` + `dequeue_decision` FSM coalesces / re-enqueues | Port FSM verbatim; index-based “pointers” in `FloodCheckEvent` |
| Priority queue | `radix_heap_queue`: bit buckets by XOR of residues vs `cur_time`, special `b==1` path, redistribute on dequeue | Fixed arrays per bucket or single slab; no `std::vector` swap on device |

CPU files to treat as source of truth for Phase 1–4:

- `tracker/cyclic.h`, `tracker/radix_heap_queue.h`, `tracker/queued_event_tracker.h`, `tracker/flood_check_event.{h,cc}`
- `flooder_matcher_interop/mwpm_event.{h,cc}`
- `matcher/alternating_tree.{h,cc}`, `matcher/mwpm.{h,cc}`
- `flooder/graph_fill_region.{h,cc}`, `flooder/graph_flooder.{h,cc}`

**Replace on device:** raw `DetectorNode*` / `GraphFillRegion*` / `AltTreeNode*` with **indices** into flat arrays; replace throws with `assert` or `TecoDecodeStatus` style errors on host path only where appropriate.

---

## 7. Integration sketch

```mermaid
flowchart LR
  CPU[UserGraph to Mwpm on CPU]
  Snap[TecoGraphSnapshot flat CSR]
  Host[pymatching_teco_decode_single_spe_host]
  Kern[tecocc kernel teco_runtime.scpp]
  CPU --> Snap
  Snap --> Host
  Host --> Kern
  Kern --> Res[TecoKernelResult edge flips]
```

- Offload decision and unsupported handling: [`teco_decoder.cc`](../src/pymatching/sparse_blossom/teco/teco_decoder.cc) + [`driver/mwpm_decoding.cc`](../src/pymatching/sparse_blossom/driver/mwpm_decoding.cc) (`PYMATCHING_ENABLE_TECO`, `PYMATCHING_REQUIRE_TECO`).
- Device decode loop: [`timeline/teco_timeline.h`](../src/pymatching/sparse_blossom/teco/timeline/teco_timeline.h) orchestrates today; Phase 4 should align this with CPU `process_timeline_until_completion` structure.

---

## 8. Git / workspace notes

- User rule: **do not create git commits** unless the user explicitly requests them.
- This repo clone may show a large `?? src/pymatching/sparse_blossom/teco/` or other untracked paths depending on branch state — verify with `git status` before assuming what is committed upstream.

---

## 9. Stage perf_opt — Persistent-context API and Mwpm reset strategy

Stage `perf_opt` introduces a **commit / decode / release** lifecycle for the
TECO single-SPE decoder, eliminating redundant per-shot `sdaaMalloc` /
`sdaaFree` and graph H→D transfers.

**New host C ABI** (`teco_runtime_api.h`):

- `pymatching_teco_context_create(graph, node_offsets, edges, &ctx)` — allocates
  device buffers, copies the CSR graph H→D, launches `pymatching_teco_init_kernel`
  (placement-new `Mwpm` + `rebuild_graph_from_csr` once).
- `pymatching_teco_context_decode(ctx, det_events, n, &result)` — copies only
  detection events H→D (~D×8 bytes), launches `pymatching_teco_decode_step_kernel`
  (resets persistent `Mwpm` + decodes), copies 16-byte result D→H.
  No `sdaaMalloc` / `sdaaFree` in the per-shot path.
- `pymatching_teco_context_destroy(ctx)` — frees all device buffers.

**C++ wrapper** (`teco_decoder.h`): `pm::teco::TecoSession` encapsulates the
above ABI. `TecoSession::commit(mwpm)` snapshots the graph; `session.decode(dets)`
runs one shot. The old `decode_detection_events_single_spe` is preserved as a
thin `commit + decode + destroy` wrapper.

**Mwpm reset strategy**: on device, `Mwpm::reset()` calls `arena.clear()`
(zeros `allocated` / `available` counters) instead of `~Arena()` (which would
be UB on the fixed-cap slab). `Arena::alloc_default_constructed()` always
placement-news the returned slot (`new (slot) T()`) to reinitialise stale
`GraphFillRegion` data from a previous decode — this is the key correctness
fix that enables safe multi-shot reuse of the persistent device `Mwpm`.

**Performance**: d=7 batch decode at **1656 µs/shot** (target was <2500).
`TecoDiffSurfaceCode` suite: **15.0 s** (down from 22.7 s, 1.5× speedup).
See `docs/teco_surface_code_bench.md` for full numbers.

---

## 10. Immediate next steps (for the next session)

1. **Mark todo `phase0-cpu-audit` in progress** (if using Cursor todos), then **add** [`docs/teco_cpu_behavior_audit.md`](teco_cpu_behavior_audit.md) with the full per-file contract audit (regenerate via readonly `explore` subagent using the plan’s file list if no prior artifact is available).
2. Mark **Phase 0 complete** only after that markdown exists and has been skimmed for gaps (especially `radix_heap_queue::dequeue` and `QueuedEventTracker::dequeue_decision`).
3. Start **Phase 1** in [`teco/tracker/`](../src/pymatching/sparse_blossom/teco/tracker/): implement real cyclic + radix heap + tracker; extend [`teco_decoder.test.cc`](../src/pymatching/sparse_blossom/teco/teco_decoder.test.cc) or add `teco_tracker_parity.test.cc` with mirrored cases from CPU `tracker/*.test.cc`.
4. After Phase 1: run review subagent on `teco/tracker/` only; then update [`PARITY.md`](../src/pymatching/sparse_blossom/teco/PARITY.md) rows for `teco_cyclic.h`, `teco_radix_heap_queue.h`, `teco_queued_event_tracker.h`, `teco_flood_check_event.h`.

---

## 10. Contacts / references

- Teco programming notes: [`docs/teco_sdaa_ai_notes.md`](teco_sdaa_ai_notes.md)
- Original PDF (if mounted): often under `ref/SDAA C编程指南_v3.1.0.pdf` in sibling trees — path may differ; see notes doc.

If anything in this handoff conflicts with the user’s latest message, **follow the user** and then reconcile `PARITY.md` and this doc in a follow-up edit.

---

## Appendix A — Phase 0 subagent prompt (copy-paste to regenerate `docs/teco_cpu_behavior_audit.md`)

Use a **readonly** `explore` subagent. Ask it to write Markdown only (no repo edits), then **you** save the body as [`docs/teco_cpu_behavior_audit.md`](teco_cpu_behavior_audit.md).

**Scope — read these CPU files (and their `.cc` if any):**

- `src/pymatching/sparse_blossom/tracker/cyclic.h`
- `src/pymatching/sparse_blossom/tracker/flood_check_event.h` (+ `flood_check_event.cc`)
- `src/pymatching/sparse_blossom/tracker/queued_event_tracker.h`
- `src/pymatching/sparse_blossom/tracker/radix_heap_queue.h`
- `src/pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.h` (+ `.cc`)
- `src/pymatching/sparse_blossom/matcher/alternating_tree.h` (+ `.cc`)
- `src/pymatching/sparse_blossom/matcher/mwpm.h` (+ `.cc`)
- `src/pymatching/sparse_blossom/flooder/graph_fill_region.h` (+ `.cc`)
- `src/pymatching/sparse_blossom/flooder/graph_flooder.h` (+ `.cc`)

**For each public type / function / operator, document:** inputs and units, outputs, side effects, preconditions, postconditions, corner cases, and a one-line **device portability** note (indices vs pointers, fixed caps, no exceptions).

**Output format:** `##` per CPU file, `###` per symbol; terse, no preamble. End with a short **“Cross-file time discipline”** anchor (`cyclic_time_int` vs `cumulative_time_int` vs widening).

---

## Appendix B — Cursor / transcript hygiene

- Parent agent transcripts may live under the user’s `.cursor/projects/.../agent-transcripts/` (UUID `.jsonl`). Use them only to recover lost subagent text if `docs/teco_cpu_behavior_audit.md` was never written to disk.
- Do **not** cite subagent IDs to the end user per product rules; parent UUIDs are optional for internal continuity.
