# Teco Surface-Code DEM Differential Bench (Stage 9)

## Overview

Stage 9 adds `TecoDiffSurfaceCode.*` gtests that compare the TECO single-SPE
device decoder against the CPU `pm::decode_detection_events` reference on
Stim-generated rotated surface-code detector error models.

## Parameter Matrix

| Distance | Physical error rate | DEM nodes | CSR edges | Max neighbors/node | Shots | Result |
|----------|--------------------:|----------:|----------:|-------------------:|------:|--------|
| 3        | 1×10⁻³             | 24        | 188       | 12                 | 200   | PASS   |
| 3        | 3×10⁻³             | 24        | 188       | 12                 | 200   | PASS   |
| 3        | 1×10⁻²             | 24        | 188       | 12                 | 200   | PASS   |
| 5        | 1×10⁻³             | 120       | 1080      | 14                 | 200   | PASS   |
| 5        | 3×10⁻³             | 120       | 1080      | 14                 | 200   | PASS   |
| 5        | 1×10⁻²             | 120       | 1080      | 14                 | 200   | PASS   |
| 7        | 1×10⁻³             | 336       | 3212      | 14                 | 200   | PASS   |
| 7        | 3×10⁻³             | 336       | 3212      | 14                 | 200   | PASS   |
| 7        | 1×10⁻²             | 336       | 3212      | 14                 | 200   | PASS   |
| 9        | 1×10⁻³             | 720       | 7160      | 14                 | 200   | PASS   |
| 9        | 3×10⁻³             | 720       | 7160      | 14                 | 200   | PASS   |
| 9        | 1×10⁻²             | 720       | 7160      | 14                 | 200   | PASS   |

**Totals: 12 (d, p) combinations × 200 shots = 2400 differential assertions.
0 mismatches, 0 UNSUPPORTED.**

## Circuit generation

Circuits are generated via `stim::generate_surface_code_circuit` with
`CircuitGenParameters(d, d, "rotated_memory_z")` and
`after_clifford_depolarization = p`. DEMs are extracted with
`stim::circuit_to_dem()`. Shots are sampled from the DEM via
`stim::DemSampler<MAX_BITWORD_WIDTH>` with fixed seeds for reproducibility.

## Comparison methodology

For each shot the test runs:

1. **Device decode**: `pm::teco::decode_detection_events_single_spe(mwpm, dets)`
   — snapshots the MatchingGraph to flat CSR, copies to device global memory,
   launches the single-SPE kernel, reads back `TecoKernelResult`.
2. **CPU decode**: `pm::decode_detection_events_for_up_to_64_observables(mwpm, dets, false)`
   — standard CPU sparse-blossom.

Both decoders use the same integer-weight MatchingGraph (built from the same
DEM via `detector_error_model_to_mwpm` with `num_distinct_weights=10000`).
Because the weight discretisation is identical, `obs_crossed` and `weight` are
asserted to be *exactly* equal (no floating-point tolerance needed).

## Capacity changes

Surface-code circuit-level DEMs have more nodes and edges than the initial
d≤5 hand-crafted tier-1 graphs. The following `teco_caps.h` constants were
bumped to accommodate d=9:

| Constant               | Old  | New  | Rationale                                         |
|------------------------|-----:|-----:|---------------------------------------------------|
| `TECO_MAX_NODES`       | 512  | 1024 | d=9 DEM has 720 nodes                             |
| `TECO_MAX_EDGES`       | 2048 | 8192 | d=9 DEM has 7160 CSR edges                        |
| `TECO_MAX_REGIONS`     | 128  | 256  | More nodes → more potential regions               |
| `TECO_MAX_ALT_TREE`    | 128  | 256  | Follows regions                                   |
| `TECO_MAX_FLOOD_EVENTS`| 4096 | 8192 | Larger graph → more flood events                  |
| `TECO_MAX_DETECTIONS`  | 128  | 256  | d=9 at p=1e-2 can have many detections            |
| `NODES_PER_GRAPH`      | 512  | 1024 | Follows TECO_MAX_NODES                            |
| `NEIGHBORS_PER_NODE`   | 8    | 16   | Circuit-level noise: max 14 neighbors (was max 6) |
| `BOUNDARY_FLAGS`       | 512  | 1024 | Follows NODES_PER_GRAPH                           |
| `REGIONS_PER_MWPM`     | 256  | 512  | Larger graph                                      |
| `ALT_TREE_NODES`       | 256  | 512  | Follows regions                                   |
| `MATCH_EDGES_PER_MWPM` | 256  | 512  | More match edges for more nodes                   |
| `RADIX_HEAP_DEPTH`     | 1024 | 2048 | Larger graph needs deeper buckets                 |
| `DETECTIONS_PER_SHOT`  | 128  | 256  | Follows TECO_MAX_DETECTIONS                       |

All data lives in `__device__ static` global memory (not SPM), so the
increased footprint is safe. A host-side per-node neighbor count check was
added to `teco_decoder.cc` to return `RESOURCE_LIMIT` before launch when
a node exceeds `NEIGHBORS_PER_NODE`.

## Runtime

Full suite (4 distance tests × 3 error rates × 200 shots = 2400 decodes):
approximately 13 seconds on the teco test server.
