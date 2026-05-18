# Stage 3 — Leaves layer is tecocc-clean

## Goal

Get the **leaf layer** of `src/pymatching/sparse_blossom/` compiling cleanly
through `tecocc` (clang-11 with `__TECOCC__` defined). Concretely: stop
relying on the dormant `PM_DEV` annotations and actually feed the leaves to
the device compiler via a dedicated device translation unit that we add to
the CMake graph in this stage.

The matching `plan.md` todo is `id: leaves` (status `in_progress`):

> annotate and make tecocc-clean the leaf layers (ints.h, arena.h, tracker/cyclic.h,
> tracker/flood_check_event.{h,cc}, tracker/queued_event_tracker.h,
> tracker/radix_heap_queue.h, flooder_matcher_interop/varying.h,
> compressed_edge.{h,cc}, region_edge.{h,cc}, mwpm_event.{h,cc}).

## Current state of the world

Before you change anything, do **all** of the following (each is a single
shell command, no edits):

```bash
bash -lc "cd /data/application/fujiayu/dev/PyMatching && git status"
bash -lc "cd /data/application/fujiayu/dev/PyMatching && git diff --stat HEAD -- src/pymatching/sparse_blossom | head -50"
bash -lc "cd /data/application/fujiayu/dev/PyMatching && git diff src/pymatching/sparse_blossom/tracker/cyclic.h | head -120"
bash -lc "cd /data/application/fujiayu/dev/PyMatching && git diff src/pymatching/sparse_blossom/tracker/radix_heap_queue.h | head -120"
bash -lc "cd /data/application/fujiayu/dev/PyMatching && cat src/pymatching/sparse_blossom/teco/kernels/teco_pymatching_device.scpp"
bash -lc "cd /data/application/fujiayu/dev/PyMatching && grep -nE 'tecocc|pymatching_teco_(runtime|kernel|leaves|decode)' CMakeLists.txt"
```

Observation summary you should arrive at:

- The leaf headers already carry `PM_DEV` annotations and `#include`
  the `teco/dev/pm_dev.h` veneer (stage 2 did this mechanically).
- The veneer (`teco/dev/pm_dev*.h`) defines `PM_DEV`, `PM_VECTOR_OF`,
  `PM_MAP_OF`, `PM_SET_OF`, `PM_UMAP_OF`, `PM_OPTIONAL`, `PM_THROW`,
  `pm::dev::{Vector,Map,Set,UnorderedMap,Optional,sort,find_if,bit_width}`.
- `teco/kernels/teco_pymatching_device.scpp` already exists and `#include`s
  the entire upstream `.cc` set in dependency order, but is **not** currently
  built by CMake; only `teco_host_runtime.scpp` and `teco_decode_kernel.scpp`
  are.
- Therefore the upstream files have never actually been compiled through
  tecocc and the `PM_DEV` annotations are dormant.

## What you will produce in this stage

1. A new tecocc-compiled object that exercises **only** the leaf layer:

   ```
   src/pymatching/sparse_blossom/teco/kernels/teco_leaves_device.scpp
   ```

   It must `#include` exactly (in this dependency order):

   - `pymatching/sparse_blossom/ints.h`
   - `pymatching/sparse_blossom/arena.h`
   - `pymatching/sparse_blossom/tracker/cyclic.h`
   - `pymatching/sparse_blossom/tracker/flood_check_event.cc`
   - `pymatching/sparse_blossom/tracker/queued_event_tracker.h`
   - `pymatching/sparse_blossom/tracker/radix_heap_queue.h`
   - `pymatching/sparse_blossom/flooder_matcher_interop/varying.h`
   - `pymatching/sparse_blossom/flooder_matcher_interop/compressed_edge.cc`
   - `pymatching/sparse_blossom/flooder_matcher_interop/region_edge.cc`
   - `pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.cc`

   and define at most one small `__device__` smoke function that touches one
   public symbol from each header (e.g. a `cyclic<uint32_t>` add, an
   `mwpm_event` constructor, a `compressed_edge` ctor) so that the linker
   actually has to resolve them and the `PM_DEV` annotations are not dead
   code. Also expose a `__global__ pymatching_teco_leaves_smoke_kernel(...)`
   and a `main()` for a standalone smoke run, mirroring
   `teco_decode_kernel.scpp`.

2. A new CMake target that compiles `teco_leaves_device.scpp` through
   `tecocc` and links a standalone binary
   `pymatching_teco_leaves_device.out`. Hook it via `add_custom_target(...)`
   so `cmake --build build-teco --target pymatching_teco_leaves` builds
   it. Match the existing pattern around `pymatching_teco_kernel`.

3. A new gtest `TecoLeaves.SmokeBinaryRuns` that `system("./build-teco/pymatching_teco_leaves_device.out")` and asserts return code 0
   and that the stdout last line contains `PASS`. Put it in
   `src/pymatching/sparse_blossom/teco/teco_decoder.test.cc` (extend, don't
   create a new file).

4. Whatever **mechanical fixes** in the leaf upstream files the tecocc build
   needs to compile. The kinds of fixes allowed are exactly the ones in
   `AGENTS.md` §3 rule 3. Top candidates you should expect:
   - Replace `std::bit_width(x)` in `tracker/radix_heap_queue.h` with
     `pm::dev::bit_width(x)`.
   - `#ifndef __TECOCC__` around any `std::ostream &operator<<(...)` overloads
     in headers and the matching `#include <sstream>` / `<iostream>`.
   - Replace any `std::vector` / `std::map` / `std::set` / `std::optional`
     **member** or **local variable** in the leaf files with the
     `PM_VECTOR_OF` / `PM_MAP_OF` / `PM_SET_OF` / `PM_OPTIONAL` macros,
     pulling a capacity tag from `teco/teco_caps.h` (add a new constant
     there if and only if no existing one fits; reuse first).
   - Replace any bare `throw std::...` with `PM_THROW(std::...(...))`.
   - Replace `std::sort` / `std::find_if` / `std::swap` with `pm::dev::sort`
     / `pm::dev::find_if` / `pm::dev::swap`.

   Do **not** edit any non-leaf file (driver/, flooder/, matcher/, search/).
   Those stages come later. If a leaf header transitively includes a
   non-leaf header that tecocc can't swallow, prefer guarding the leaf-side
   include with `#ifndef __TECOCC__` over editing the included file.

## Definition of done (all must hold)

- [ ] `bash .cursor/harness/scripts/build.sh` exits 0 with both
      `pymatching_teco_runtime`, `pymatching_teco_kernel`, and the new
      `pymatching_teco_leaves` targets built.
- [ ] `bash .cursor/harness/scripts/test_teco.sh` exits 0 with at least one
      test in suite `TecoLeaves` passing.
- [ ] `bash .cursor/harness/scripts/smoke.sh` exits 0.
- [ ] `bash .cursor/harness/scripts/test_cpu_safety.sh` exits 0.
- [ ] `.cursor/harness/state/STATUS.json` updated: `current_stage` stays
      `"leaves"` until commit; after commit, set `stages.leaves.status` to
      `"completed"`, fill `completed_at_utc` and `commit_sha`, set
      `current_stage` to `"flooder"`.
- [ ] `bash .cursor/harness/scripts/commit_stage.sh leaves` succeeds.

Then print `STAGE_LEAVES_DONE` on a single line and stop.

## When to give up

If the same leaf file fails to compile cleanly under tecocc after 3
mechanical-fix attempts, dump a diagnostic markdown block into
`.cursor/harness/logs/stage-leaves-blocked.md`:

```
# stage-leaves blocked
file: <path>
attempts: 3
last_command: <exact bash -lc command>
last_error: |
  <last 30 lines>
hypothesis: <one paragraph>
next_action: <what you would try with more time / more guidance>
```

Then print `STAGE_LEAVES_BLOCKED: <one-line reason>` on a single line and
stop. Do not push, do not commit, do not partially update `STATUS.json` —
leave the in_progress stage marker alone so the next run can pick up.

## Anti-checklist

- Do not touch `flooder/`, `matcher/`, `search/`, `driver/`. Those are later
  stages.
- Do not edit `teco/dev/pm_dev*.h` unless a leaf file genuinely needs a
  veneer feature that does not exist yet — and in that case extend, do not
  rename or remove.
- Do not change algorithm bodies in leaf `.cc` files.
- Do not delete or weaken any existing CPU-side gtest.
- Do not introduce new external dependencies.
