---
name: PyMatching Teco Port Plan
overview: Port PyMatching's sparse-blossom decoder to a TECO accelerator so that ALL of PyMatching's existing C++ code (driver/, flooder/, matcher/, tracker/, search/, arena.h, ...) compiles and runs as __device__ code on a single SPE. Preserve the existing PyMatching code structure, class layout, control flow, and naming as much as possible. Modifications are limited to (a) annotating functions/methods with __device__ via a portable macro, and (b) swapping the few language features tecocc cannot accept (selected STL containers, exceptions, <bit>) for behaviour-equivalent replacements. The whole port is gated by PYMATCHING_ENABLE_TECO so the default CPU build is byte-identical to upstream.
todos:
  - id: cleanup
    content: "Cleanup done: legacy port archived under teco_legacy/, driver/mwpm_decoding.{cc,test.cc} restored to upstream baseline, build-teco wiped."
    status: completed
  - id: skeleton
    content: "Stage 1 done: empty __global__ kernel + tecocc-built extern C host runtime + CMake wiring. Standalone smoke binary and a gtest run end-to-end."
    status: completed
  - id: decision_inplace_vs_mirror
    content: "Decision: in-place. Upstream files under src/pymatching/sparse_blossom/ are edited directly. Host build is recovered via #ifndef __TECOCC__ at the typedef and PM_THROW macros."
    status: completed
  - id: dev_compat_layer
    content: "Stage 2: device-compatible STL replacements and macros: PM_DEV, pm::dev::Vector<T,N>, pm::dev::Map, pm::dev::Set, pm::dev::Optional, pm::dev::sort/find_if/swap, bit_width fallback. Surface as drop-in typedefs (PM_VECTOR_OF / PM_MAP_OF / ...) so the algorithm code keeps reading like upstream PyMatching."
    status: completed
  - id: leaves
    content: "Stage 3: annotate and make tecocc-clean the leaf layers (ints.h, arena.h, tracker/cyclic.h, tracker/flood_check_event.{h,cc}, tracker/queued_event_tracker.h, tracker/radix_heap_queue.h, flooder_matcher_interop/varying.h, compressed_edge.{h,cc}, region_edge.{h,cc}, mwpm_event.{h,cc})."
    status: in_progress
  - id: flooder
    content: "Stage 4: annotate and convert flooder/detector_node.{h,cc}, flooder/graph.{h,cc}, flooder/graph_fill_region.{h,cc}, flooder/match.{h,cc}, flooder/graph_flooder.{h,cc}."
    status: pending
  - id: matcher
    content: "Stage 5: annotate and convert matcher/alternating_tree.{h,cc}, matcher/mwpm.{h,cc}, search/* (search_graph, search_detector_node, search_flooder)."
    status: pending
  - id: driver
    content: "Stage 6: annotate and convert driver/mwpm_decoding.{h,cc}. Decode entry point pm::decode_detection_events(...) is now __device__-callable."
    status: pending
  - id: kernel_glue
    content: "Stage 7: replace the stage-1 placeholder kernel body with: build pm::MatchingGraph from the snapshot in device SPM, build a pm::Mwpm wrapping it, call pm::decode_detection_events, write the obs_mask / weight result back."
    status: pending
  - id: differential_tier1
    content: "Stage 8: differential gtest vs CPU on the handful of unit cases used by the legacy port (line chains, bypass, disjoint pairs, boundary pair, small grid). 0 mismatches required."
    status: pending
  - id: differential_surface_code
    content: "Stage 9: Stim surface-code DEM differential test for d=3,5,7,9 at p=1e-3,3e-3,1e-2; 0 mismatches and 0 UNSUPPORTED for every shot."
    status: pending
isProject: false
---

# PyMatching Teco Port Plan (in-place __device__ port, single SPE)

## What we are actually building

We take PyMatching's existing CPU sparse-blossom decoder — `driver/mwpm_decoding.cc`, `matcher/mwpm.cc`, `flooder/graph_flooder.cc`, `flooder/detector_node.cc`, `flooder/graph_fill_region.cc`, `tracker/radix_heap_queue.h`, `arena.h`, … — and make all of it compile and run as `__device__` code on the TECO accelerator's SPE.

The single `__global__` kernel does little more than wrap a call to `pm::decode_detection_events(mwpm, ...)`. Everything inside that call — graph flooding, alternating tree management, blossom create/shatter, observable extraction — runs as device code on one SPE.

The hard constraint is: **the existing PyMatching code structure stays put.** Classes, methods, member layouts, control flow, file names, function names, and the algorithmic body of each function must look like upstream PyMatching to anyone reading the file. We only touch what tecocc forces us to touch, and we do it in a way that the host CPU build remains correct and byte-equivalent in behaviour to upstream.

## What "minimal modification" means in practice

Allowed kinds of edits to upstream PyMatching files:

1. Annotation only: prefix every function, method, constructor, destructor, and operator with a portable `PM_DEV` macro that expands to `__device__` under tecocc and to nothing under host g++/clang. Algorithm code does not move, does not get split, does not get rewritten.
2. Container substitution at typedef / member-declaration boundary only: where a class member is a `std::vector<T>`, a `std::map<K,V>`, etc., the declaration becomes `PM_VECTOR_OF(T, cap_tag)` / `PM_MAP_OF(K, V, cap_tag)`. The macro expands to `std::vector<T>` for the host build and to a fixed-capacity `pm::dev::Vector<T, cap>` (with the same public API: `push_back`, `size`, `operator[]`, `begin`, `end`, `data`, `clear`, `reserve`, `emplace_back`, …) for the tecocc build. The method bodies that use these members do not change.
3. Local replacement of `throw X(...)` with `PM_THROW(X(...))` (expands to `throw` on host, to `return` with a status flag on device). This is the one place where control flow is touched; we may need a thread-local-equivalent `pm::dev::set_error(...)` plus an early-return pattern. Each call site is mechanical.
4. The `arena.h` placement-new / destructor dance is the only structural shim — device cannot use `operator new(void*) T(...)`. We replace it with a fixed-capacity slab whose `alloc_default_constructed()` returns a pointer into an in-place array, keeping the same `T*` interface used elsewhere.

Everything else stays. `Mwpm::process_event`, `GraphFlooder::run_until_next_mwpm_notification`, `DetectorNode::compute_local_radius_at_time_bounded_by_region`, `radix_heap_queue::pop`, etc., are not rewritten.

## Edit strategy (decided)

**In-place.** Edits land directly in the upstream files under `src/pymatching/sparse_blossom/`. There is exactly one source tree. The macros (`PM_DEV`, `PM_VECTOR_OF`, `PM_THROW`, …) switch on `__TECOCC__`:

- Under host g++/clang (default CPU build), `__TECOCC__` is not defined. `PM_DEV` expands to empty, `PM_VECTOR_OF(T, cap)` expands to `std::vector<T>`, `PM_THROW(X)` expands to `throw X;`. Behaviour is identical to upstream.
- Under tecocc (`-DPYMATCHING_ENABLE_TECO=1` + `.scpp` TU), `__TECOCC__` is defined. `PM_DEV` expands to `__device__`, `PM_VECTOR_OF(T, cap)` expands to `pm::dev::Vector<T, cap>`, `PM_THROW(X)` expands to a device-side status return.

Every upstream file gets the same mechanical macro veneer; the algorithm bodies do not change. Reviewers can see the macro-only diff with `git diff` and confirm no algorithm-level edit slipped in.

## High-level architecture (after the decision is taken)

```mermaid
flowchart LR
    Py[Python / UserGraph]
    UG[CPU pm::Mwpm]
    Snap["Host: serialize MatchingGraph<br/>into device-readable buffers"]
    HostRT["teco_host_runtime.scpp<br/>sdaaMalloc/Memcpy/Launch/Free"]
    Kernel["__global__ teco_decode_kernel"]
    DevMwpm["__device__ pm::Mwpm + pm::MatchingGraph<br/>(same classes, fixed-cap members)"]
    DevDecode["__device__ pm::decode_detection_events"]
    Result["TecoKernelResult: obs_mask, weight"]

    Py --> UG --> Snap --> HostRT --> Kernel
    Kernel -->|rehydrate| DevMwpm
    DevMwpm --> DevDecode
    DevDecode --> Result --> HostRT
```

- The CPU still owns Python bindings, `UserGraph` construction, DEM loading, and `UserGraph::to_mwpm`. None of that runs on the device.
- The host adapter (still in `teco/teco_decoder.cc`) takes the resulting `pm::Mwpm` and serialises just enough state to rebuild an equivalent `pm::MatchingGraph` on the device. Because `MatchingGraph` is now device-compatible, "rebuild on the device" means filling its fixed-capacity members from the serialised buffers — same class, same methods.
- The kernel constructs `pm::Mwpm` (using its existing constructors, now `__device__`), calls `pm::decode_detection_events(mwpm, detection_events, obs_ptr, weight, /*edge_correlations=*/false)` (the upstream entry point, now `__device__`), and writes the result into the kernel output struct.
- The host adapter then forwards `obs_mask`/`weight` back to the caller.

## Device-compatible standard-library replacements (stage 2 details)

These live in `src/pymatching/sparse_blossom/teco/dev/`:

- `pm_dev.h`: declares the `PM_DEV` macro; on device it is `__device__`, on host it is empty.
- `pm_dev_vector.h`: `pm::dev::Vector<T, Cap>`. STL-shaped: `size()`, `capacity()`, `operator[]`, `at()`, `front()`, `back()`, `push_back(const T&)`, `push_back(T&&)`, `emplace_back(Args&&...)`, `pop_back()`, `clear()`, `reserve()` (no-op past Cap), `resize()`, `begin()`, `end()`, `data()`, `empty()`. Implemented over `T storage_[Cap]; size_t size_;`. No allocator, no placement new.
- `pm_dev_map.h`: `pm::dev::Map<K, V, Cap>`. Backing store is a sorted array; `operator[]`, `at`, `find`, `lower_bound`, `insert`, `emplace`, `erase`, `size`, `clear`, `begin`, `end`, iterator-style traversal. Only the API surface PyMatching actually uses.
- `pm_dev_set.h`: `pm::dev::Set<K, Cap>`. Sorted-array set with the API PyMatching uses (`insert`, `find`, `erase`, `count`, `size`, `clear`, range-for).
- `pm_dev_unordered_map.h`: `pm::dev::UnorderedMap<K, V, Cap>`. Open-addressing hash table with the API PyMatching uses.
- `pm_dev_list.h`: `pm::dev::List<T, Cap>`. Doubly-linked list over a fixed slab. Used only by `driver/user_graph.h`; that path runs only on host so this header may end up host-only.
- `pm_dev_optional.h`: `pm::dev::Optional<T>` — tagged value, no exceptions, no `__throw_bad_optional_access`. Provides `has_value()`, `value()` (assert + return, no throw), `operator bool()`, `reset()`, `emplace()`.
- `pm_dev_algorithm.h`: `pm::dev::sort` (insertion sort: simple, correct, sufficient for our sizes), `pm::dev::find_if`, `pm::dev::swap`, `pm::dev::move`, `pm::dev::clamp` (already in `<algorithm>` for both targets).
- `pm_dev_bit.h`: `pm::dev::bit_width(x)` via `__builtin_clz` for the device path (works under clang-11), forwards to `std::bit_width` on host if available, otherwise the same builtin.
- `pm_dev_error.h`: `PM_THROW(expr)`. On host: `throw expr;`. On device: stores a status code in a static thread-state struct and returns from the enclosing function via a sentinel value (we'll codify the convention; some functions will need a small wrapper to propagate it).

The typedef macros at use sites:

```cpp
#ifdef __TECOCC__
  #define PM_VECTOR_OF(T, CapTag)        pm::dev::Vector<T, CapTag>
  #define PM_MAP_OF(K, V, CapTag)        pm::dev::Map<K, V, CapTag>
  #define PM_SET_OF(K, CapTag)           pm::dev::Set<K, CapTag>
  #define PM_UMAP_OF(K, V, CapTag)       pm::dev::UnorderedMap<K, V, CapTag>
  #define PM_LIST_OF(T, CapTag)          pm::dev::List<T, CapTag>
  #define PM_OPTIONAL(T)                 pm::dev::Optional<T>
#else
  #define PM_VECTOR_OF(T, CapTag)        std::vector<T>
  ...
#endif
```

`CapTag` is a constexpr integer constant (e.g. `pm::caps::NEIGHBORS_PER_NODE`) chosen big enough for surface code d=9. The host build ignores it.

## Per-file conversion procedure (stages 3–6)

For each upstream PyMatching file, in dependency order (leaves first), do exactly:

1. Add `#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"` near the top.
2. Prefix every function declaration / definition and every method (constructors, destructors, operators) with `PM_DEV`. Mechanical search/replace, no rewriting.
3. For each member declaration that is a `std::vector<T>`, `std::map<K,V>`, `std::set<K>`, `std::unordered_map<K,V>`, `std::list<T>`, `std::optional<T>`, replace with the matching `PM_VECTOR_OF(T, cap_tag)` / `PM_MAP_OF(...)` macro. Choose `cap_tag` from a small set of constants defined in `teco/teco_caps.h` (already exists).
4. For local variables of those types: same.
5. Replace `throw X(...)` with `PM_THROW(X(...))`.
6. Replace `std::sort` / `std::find_if` / `std::swap` / `std::move` (algorithm) with `pm::dev::sort` etc. using the same arguments.
7. Replace `std::bit_width(x)` with `pm::dev::bit_width(x)`.
8. Build the file under tecocc as part of the device TU. Fix compile errors one-by-one. Do not refactor.

Algorithm-level code (the bodies of `Mwpm::process_event`, `GraphFlooder::run_until_next_mwpm_notification`, etc.) is not edited.

## Stages of work

1. (done) Cleanup + plumbing skeleton.
2. Build the `teco/dev/` device-compatible STL replacement layer. Header-only. Unit tests for each container under host g++ (since they compile under both).
3. Convert the leaf layer files (no algorithm changes, just annotation + typedefs).
4. Convert the flooder layer.
5. Convert the matcher and search layers.
6. Convert the driver layer (`driver/mwpm_decoding.{h,cc}` becomes device-callable, except for the `decode_detection_events_to_edges` correlated-reweighting path which remains host-only, since it is not in scope).
7. Replace stage-1 kernel body: host serialises `pm::MatchingGraph` -> device buffers; kernel rebuilds an equivalent `pm::Mwpm` on device by calling its constructors and `MatchingGraph::add_edge` / `add_boundary_edge` (same upstream methods, now `__device__`); kernel calls `pm::decode_detection_events`; result copied back.
8. Differential gtest on the small hand-built unit cases.
9. Differential gtest on Stim surface-code DEMs for d=3,5,7,9 at p in {1e-3, 3e-3, 1e-2}. 0 mismatches and 0 UNSUPPORTED.

## Risks & mitigations

- `MatchingGraph::nodes` is large (each `DetectorNode` has 3+ vectors of neighbors). With fixed capacities we will burn SPM heavily. Mitigation: cap `NEIGHBORS_PER_NODE` at 8 (surface code's max is 6 for d≤9), cap `MAX_NODES` at 512. Compute the total workspace size and `static_assert` it under, say, 200 KB to fit in SPM.
- `<optional>` is required by `flooder/detector_node.h`. `pm::dev::Optional<T>` resolves it without invoking `__throw_bad_optional_access`.
- `radix_heap_queue.h` uses `std::bit_width`; replaced via `pm::dev::bit_width` (clang-11 builtin).
- `arena.h` uses placement new and `~T()`. Replaced by a fixed-capacity slab with default-constructed slots; the dtor pass at the end becomes a no-op since slots live for the kernel lifetime.
- `Mwpm::reset()` is called on error paths after exceptions. After `PM_THROW` becomes an early-return status, those reset paths need to be reached via a normal `if (status != ok) return ...;` chain. Acceptable mechanical edit.
- `decode_detection_events_to_edges` includes a `SearchFlooder` traversal that uses lots of pointer arithmetic against vector storage. We keep it out of scope, but if a future scope expansion requires it, the same mechanical procedure applies.

## Acceptance criteria

- `cmake -DPYMATCHING_ENABLE_TECO=ON build-teco && cmake --build build-teco -j` succeeds, including the tecocc-built object.
- `cmake -DPYMATCHING_ENABLE_TECO=OFF build && cmake --build build -j && ctest` is byte-equivalent to upstream (no behavioural drift in CPU PyMatching).
- `pymatching_tests --gtest_filter=Teco*` is all green.
- Surface-code differential: for every shot in the DEM-driven test suite, `obs_crossed` and `weight` match the CPU decoder exactly, and the kernel never returns UNSUPPORTED or RESOURCE_LIMIT.
