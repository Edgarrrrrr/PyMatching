# Stage perf_opt — Decouple graph commit from decode + Mwpm per-shot reset

## Why

Today every device decode does:

1. host snapshot `MatchingGraph` → CSR (O(N+E)),
2. **5× sdaaMalloc + 4× sdaaMemcpy H2D** (~174 KB for d=9 — graph header,
   node_offsets, edges, detection_events, result),
3. kernel launch,
4. inside the kernel: `new (s_mwpm_buf) pm::Mwpm()` (placement-new ~MB
   of fixed-cap containers + arenas) + `rebuild_graph_from_csr` (O(N+E)
   push_back),
5. real decode,
6. sdaaDeviceSynchronize + 1× sdaaMemcpy D2H,
7. **5× sdaaFree**.

For N shots on the same graph (the typical case — `TecoDiffSurfaceCode`
does 200 shots per (d,p)), steps 1, 2 (except detection_events), 4 are
all redundant. The host↔device traffic is amplified 200× even though the
graph never changes.

Observed cost: d=9 surface code = **~11.6 ms / shot**, vs CPU PyMatching
which is <100 μs / shot — i.e. we are ~100× slower than CPU on the same
math. Goal: get this down to <2 ms / shot at d=9 by collapsing the
per-shot work to just `detection_events` upload + decode + result
download.

## What you will produce

### 1. New host C ABI for batch / persistent-graph decoding

In `src/pymatching/sparse_blossom/teco/teco_runtime_api.h`, add:

```c
// Opaque handle. Owns the device-side graph buffers AND the device-side
// pm::Mwpm slot. Lives across many decode calls.
typedef struct TecoDeviceContext TecoDeviceContext;

extern "C" {

// One-time: copy the snapshot to device, launch a tiny graph-init kernel
// that builds pm::Mwpm + walks CSR into mwpm.flooder.graph once.
// Returns 0 on success, error status word on failure.
uint32_t pymatching_teco_context_create(
    const pm::teco::TecoGraphHeader* graph,
    const uint64_t* node_offsets,
    const pm::teco::TecoFlatEdge* edges,
    TecoDeviceContext** out_ctx);

// Per shot: copy detection_events H→D, launch decode kernel (which only
// resets per-shot state on the persistent Mwpm), copy result D→H.
uint32_t pymatching_teco_context_decode(
    TecoDeviceContext* ctx,
    const uint64_t* detection_events,
    uint64_t num_detection_events,
    pm::teco::TecoKernelResult* result);

// One-time at end: sdaaFree all device buffers, free the host struct.
void pymatching_teco_context_destroy(TecoDeviceContext* ctx);

}
```

### 2. New host C++ helper in `teco_decoder.{h,cc}`

```cpp
namespace pm { namespace teco {

class TecoSession {
   public:
    static TecoSession commit(const pm::Mwpm& mwpm);   // throws on failure
    TecoDecodeResult decode(const std::vector<uint64_t>& detection_events);
    ~TecoSession();
    // movable, non-copyable

   private:
    TecoDeviceContext* ctx_;
    pm::weight_int negative_weight_sum_;   // captured once at commit
    pm::obs_int negative_weight_obs_mask_;
    size_t num_observables_;
    // ... whatever bookkeeping is shared across shots
};

}}  // namespace pm::teco
```

The existing `decode_detection_events_single_spe(mwpm, dets)` MUST keep
working unchanged (used by every existing gtest). Re-implement its body
as a thin one-shot wrapper:

```cpp
TecoDecodeResult decode_detection_events_single_spe(
    const pm::Mwpm& mwpm, const std::vector<uint64_t>& dets) {
    auto session = TecoSession::commit(mwpm);
    return session.decode(dets);
}
```

### 3. Kernel-side split

In `src/pymatching/sparse_blossom/teco/kernels/teco_decode_kernel.scpp`:

- Split the existing `__global__ pymatching_teco_decode_kernel(...)` into
  two `__global__` entry points:

  - `__global__ pymatching_teco_init_kernel(graph_hdr, node_offsets, edges)`:
    - placement-new `s_mwpm_buf` once,
    - `rebuild_graph_from_csr(mwpm, ...)`,
    - set a `__device__ static bool s_mwpm_ready = true;` flag.

  - `__global__ pymatching_teco_decode_step_kernel(detection_events, n, result)`:
    - if `!s_mwpm_ready`, write `DEVICE_ERROR` and return.
    - find `mwpm` via `reinterpret_cast<pm::Mwpm*>(s_mwpm_buf)`.
    - **reset per-shot state** (see Gotcha #1 below).
    - copy detection_events into device-local `dev::Vector<uint64_t, DETECTIONS_PER_SHOT>`.
    - `pm::decode_detection_events(*mwpm, det_events, obs_buf, weight, false)`.
    - write `obs_mask + weight + status` into `result`.

- The standalone `main()` in this file (smoke binary) must be updated to
  call `init_kernel` once then `decode_step_kernel` for both the empty
  syndrome and the {0, 2} cases. The standalone smoke must still print
  `teco_decode_kernel smoke: PASS`.

### 4. Host runtime in `teco_host_runtime.scpp`

Replace the single `pymatching_teco_decode_host` extern C with three
extern C functions matching the new ABI. `TecoDeviceContext` is a struct
that holds:

```cpp
struct TecoDeviceContext {
    pm::teco::TecoGraphHeader header;        // host-side copy for negative-weight bookkeeping
    pm::teco::TecoGraphHeader* dev_graph;    // tiny, kept alive
    uint64_t*                  dev_node_offsets;
    pm::teco::TecoFlatEdge*    dev_edges;
    pm::teco::TecoKernelResult* dev_result;
    uint64_t*                  dev_detection_events;
    uint64_t                   dev_det_capacity;  // grow if needed
};
```

`pymatching_teco_context_create` does the 5× sdaaMalloc + 3× sdaaMemcpy
(graph, node_offsets, edges) AND launches the init kernel. The
detection_events buffer is pre-sized to `TECO_MAX_DETECTIONS * sizeof(uint64_t)`
so per-shot decode never needs to grow it.

`pymatching_teco_context_decode` ONLY does:

- `sdaaMemcpy(detection_events H→D)` (small, ~D × 8 bytes),
- launch `pymatching_teco_decode_step_kernel<<<1>>>(...)`,
- `sdaaDeviceSynchronize()`,
- `sdaaMemcpy(result D→H, 16 B)`.

NO sdaaMalloc / sdaaFree in the per-shot path.

`pymatching_teco_context_destroy` does the 5× sdaaFree at end.

Keep the **old** `pymatching_teco_decode_host` extern C around as a thin
wrapper (`create + decode + destroy` in one call) so the standalone
smoke binary keeps working if you don't want to rewrite that part.

### 5. New gtest `TecoBatchSession.*` in `teco_decoder.test.cc`

Add a test that exercises the new path directly:

- `TecoBatchSession.LineChainD3` — commit once, decode 5 times with
  different detection sets, assert each matches CPU.
- `TecoBatchSession.SurfaceD5MultipleShots` — commit once on a d=5
  rotated surface-code DEM, decode 50 shots, assert all match CPU.
- `TecoBatchSession.HighShotRate` — commit once on d=7 DEM, decode 200
  shots, **measure wall time** with `std::chrono::steady_clock`, print
  `[BATCH] d=7 shots=200 wall_ms=X us_per_shot=Y` to stdout. No assert
  on the timing — just observable in the test output.

DO NOT delete or change the existing `TecoTier1.*`, `TecoDiffSurfaceCode.*`,
`TecoDecoder.*` tests — they exercise the old wrapper API and must
continue to pass (proves backwards compat).

### 6. Surface-code differential — bonus check

After all other guards pass, run `TecoDiffSurfaceCode.*` again. Its
runtime should drop from ~12 s to **substantially less** (target: under
3 s for the whole suite). Record the before/after numbers in
`docs/teco_surface_code_bench.md` under a new "Stage perf_opt" section.

## Gotcha #1: pm::Mwpm::reset() and ~Arena()

Upstream `Mwpm::reset()` (`matcher/mwpm.cc:475-483`):

```cpp
PM_DEV void Mwpm::reset() {
    for (auto &n : flooder.graph.nodes) n.reset();
    for (auto &m : search_flooder.graph.nodes) m.reset();
    flooder.queue.clear();
    node_arena.~Arena();
    flooder.region_arena.~Arena();
}
```

This calls **destructors** on the arenas without placement-new'ing
fresh ones. On host this works because `pm::Arena<T>` is malloc-backed
and the dtor frees memory; the next `alloc_*` call lazily creates new
storage.

On device, `pm::dev::Arena<T, Cap>` is a fixed-cap slab. Calling its
dtor and then `alloc_*` on the destroyed object is UB.

**Two acceptable fixes**:

(a) Add a `clear()` method to `pm::dev::Arena<T, Cap>` that just zeros
    `allocated.value` and `available.value` (slots live the kernel
    lifetime anyway, so nothing else needs to happen). Then under
    `__TECOCC__`, change `Mwpm::reset()` to call
    `node_arena.clear()` / `region_arena.clear()` instead of `.~Arena()`.
    Guard with `#ifdef __TECOCC__` so host build is byte-identical.

(b) After calling `~Arena()`, immediately placement-new a fresh one:
    `new (&node_arena) decltype(node_arena)();`. Slot dtors don't run
    (already noted in `pm_dev_arena.h`), so this is logically equivalent
    to clear(). Same `#ifdef` guard.

Either is fine; (a) is cleaner. Document your choice in
`docs/teco_handoff.md`.

Also check `pm::DetectorNode::reset()`: it must work on the
device-flavoured `DetectorNode` (which has fixed-cap vectors of
neighbors/weights/obs). Look at its body, make sure `clear()` is used
not anything that assumes std::vector semantics.

## Gotcha #2: Backward-compat smoke binary

`teco_decode_kernel.scpp::main()` is currently the standalone smoke that
launches the old combined kernel directly with `<<<1>>>`. Either:

(a) Rewrite `main()` to use `init_kernel + decode_step_kernel`, OR

(b) Keep the old `pymatching_teco_decode_kernel` as a small wrapper
    `__global__` that internally does init + decode in one call (for
    smoke's convenience).

Either is fine. The standalone smoke binary `pymatching_teco_decode_kernel.out`
must still build and print PASS.

## Gotcha #3: Capacity for detection_events device buffer

`dev_detection_events` lives across decode calls in the
TecoDeviceContext. Pre-allocate it to
`TECO_MAX_DETECTIONS * sizeof(uint64_t) = 2048 bytes` once. The per-shot
`sdaaMemcpy` size is `n * sizeof(uint64_t)` (only the actually-used
prefix).

## Gotcha #4: Mwpm carries observable bookkeeping that depends on the graph

`negative_weight_sum`, `negative_weight_obs_mask` are graph-level. Capture
them in `TecoSession::commit()` and apply them in `TecoSession::decode()`
when xor'ing into the final obs_mask and adding into the weight (same as
the current single-shot code in `decode_detection_events_single_spe`).

## Definition of done (all must hold)

- [ ] `bash .cursor/harness/scripts/build.sh` exits 0 — all 6 teco targets
      (`pymatching_teco_runtime`, `pymatching_teco_kernel`,
      `pymatching_teco_leaves`, `pymatching_teco_flooder`,
      `pymatching_teco_matcher`, `pymatching_teco_driver`) plus
      `pymatching_tests` build cleanly.
- [ ] `bash .cursor/harness/scripts/test_teco.sh` exits 0 — the existing
      19 Teco-side gtests plus the new `TecoBatchSession.*` cases (≥3
      tests) all pass. **Zero regressions.**
- [ ] `bash .cursor/harness/scripts/smoke.sh` exits 0.
- [ ] `bash .cursor/harness/scripts/test_cpu_safety.sh` exits 0 (116
      upstream tests pass; CPU-only build behaves identically).
- [ ] `TecoBatchSession.HighShotRate` prints a `[BATCH]` line with
      `us_per_shot < 2500` (i.e. d=7 batch decoding under 2.5 ms/shot).
      If your number is larger, dig in to find why (most likely cause:
      Mwpm reset is doing unexpected re-init work).
- [ ] `docs/teco_surface_code_bench.md` updated with a new "Stage
      perf_opt" section recording before / after wall times for
      `TecoDiffSurfaceCode.D{3,5,7,9}`.
- [ ] `docs/teco_handoff.md` updated with one paragraph describing the
      new commit/decode/release API and the Mwpm reset strategy.
- [ ] `.cursor/harness/state/STATUS.json` updated:
      `stages.perf_opt = completed` (with `commit_sha` + `completed_at_utc`),
      `current_stage = "done"`.
- [ ] `bash .cursor/harness/scripts/commit_stage.sh perf_opt` succeeds.

Then print `STAGE_PERF_OPT_DONE` on a single line and stop.

## When to give up

If after 3 mechanical fix cycles the build cannot link or
`TecoDiffSurfaceCode.*` starts failing (proving regression), dump
diagnostic context into
`.cursor/harness/logs/stage-perf_opt-blocked.md`:

```
# stage-perf_opt blocked
file: <path>
attempts: 3
last_command: <bash -lc line>
last_error: |
  <last 30 lines>
hypothesis: <one paragraph>
next_action: <what would unblock>
```

Then print `STAGE_PERF_OPT_BLOCKED: <one-line reason>` on a single line
and stop. Do NOT commit, do NOT push, do NOT change STATUS.json.

## Anti-checklist

- Do NOT change the existing `TecoTier1.*`, `TecoDiffSurfaceCode.*`,
  `TecoDecoder.*` gtests or weaken any of them.
- Do NOT delete the old `pymatching_teco_decode_host` extern C entry —
  keep it as a wrapper.
- Do NOT touch `src/pymatching/sparse_blossom/teco_legacy/`.
- Do NOT introduce a second `__device__ static` Mwpm slot (there is
  already one in `teco_decode_kernel.scpp` and a duplicate in
  `teco_driver_device.scpp` — the latter is for driver smoke and stays
  isolated; do NOT consolidate it in this stage).
- Do NOT introduce new dependencies.
- Do NOT add any algorithm-level changes to upstream PyMatching code in
  flooder/, matcher/, search/, driver/. The Mwpm reset fix is allowed in
  `matcher/mwpm.cc` because that's the documented allowed scope of
  `#ifdef __TECOCC__` mechanical edits.
