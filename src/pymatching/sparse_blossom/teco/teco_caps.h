// Fixed device-side capacities for the single-SPE PyMatching kernel.
//
// Sized for surface-code shots up to d=9, which is the initial in-scope
// target. Numbers are intentionally generous so the kernel never has to
// reject a real surface-code shot.
//
// Two groups of constants live here:
//
//   * TECO_MAX_*: kernel-level limits (number of nodes, edges, detection
//     events, etc.). Used by the host adapter to validate inputs and by
//     the kernel to size top-level workspaces.
//
//   * PM_CAP_*: per-container capacity tags. Every PM_VECTOR_OF / PM_MAP_OF
//     / etc. at an upstream PyMatching call site takes one of these as the
//     second macro argument. On host they are ignored (vector is unbounded);
//     on device they become the fixed slot count of pm::dev::Vector etc.

#ifndef PYMATCHING_TECO_CAPS_H
#define PYMATCHING_TECO_CAPS_H

#include <cstddef>
#include <cstdint>

namespace pm {
namespace teco {

// d=9 rotated surface-code circuit-level DEM: 720 nodes, 7160 CSR edges,
// max 14 neighbors per node. Bumped from the d≤5 values to cover d≤9.
constexpr uint64_t TECO_MAX_NODES        = 1024;
constexpr uint64_t TECO_MAX_EDGES        = 8192;
constexpr uint64_t TECO_MAX_REGIONS      = 256;
constexpr uint64_t TECO_MAX_ALT_TREE     = 256;
constexpr uint64_t TECO_MAX_FLOOD_EVENTS = 8192;
constexpr uint64_t TECO_MAX_DETECTIONS   = 256;

constexpr uint64_t TECO_BOUNDARY = UINT64_MAX;
constexpr int64_t  TECO_INF_TIME = INT64_MAX / 4;

}  // namespace teco

namespace caps {

// MatchingGraph-level vectors.
// d=9 rotated surface-code circuit-level DEM has 720 nodes; 1024 gives margin.
inline constexpr std::size_t NODES_PER_GRAPH            = 1024;
// Circuit-level noise model creates correlated error edges; surface-code DEM
// nodes can have up to 14 neighbors (vs 6 for the ideal graph).
inline constexpr std::size_t NEIGHBORS_PER_NODE         = 16;
inline constexpr std::size_t OBSERVABLES_PER_EDGE       = 1;     // bit-packed; container holds id list, so small
inline constexpr std::size_t NEGATIVE_DETS_PER_GRAPH    = 128;
inline constexpr std::size_t NEGATIVE_OBS_PER_GRAPH     = 64;
inline constexpr std::size_t BOUNDARY_FLAGS_PER_GRAPH   = 1024;
inline constexpr std::size_t PREVIOUS_WEIGHTS_PER_GRAPH = 256;
inline constexpr std::size_t IMPLIED_WEIGHT_RULES       = 64;
inline constexpr std::size_t IMPLIED_WEIGHTS_PER_RULE   = 16;
inline constexpr std::size_t IMPLIED_WEIGHTS_PER_EDGE   = 1;   // unused for surface code

// Region / matcher-level vectors.
inline constexpr std::size_t REGIONS_PER_MWPM           = 512;
inline constexpr std::size_t ALT_TREE_NODES_PER_MWPM    = 512;
inline constexpr std::size_t ALT_TREE_CHILDREN          = 16;
inline constexpr std::size_t BLOSSOM_CHILDREN           = 64;
inline constexpr std::size_t SHELL_NODES_PER_REGION     = 256;
inline constexpr std::size_t MATCH_EDGES_PER_MWPM       = 512;

// Tracker-level vectors.
inline constexpr std::size_t RADIX_HEAP_BUCKETS         = 33;
inline constexpr std::size_t RADIX_HEAP_BUCKET_DEPTH    = 2048;

// Search-flooder vectors (kept for symmetry; not yet exercised in scope).
inline constexpr std::size_t SEARCH_NODES_PER_GRAPH     = NODES_PER_GRAPH;
inline constexpr std::size_t SEARCH_NEIGHBORS_PER_NODE  = NEIGHBORS_PER_NODE;
inline constexpr std::size_t SEARCH_NEG_EDGES_PER_GRAPH = 64;

// Driver-level vectors.
inline constexpr std::size_t DETECTIONS_PER_SHOT        = 256;

// Fallback caps used when nothing more specific was picked at the call site.
// Anything that ends up using a DEFAULT_* probably wants its own constant
// later, but the fallback keeps host (vector, ignored) and device (fixed
// slab) consistent during initial bring-up.
inline constexpr std::size_t DEFAULT_VEC                = 64;
inline constexpr std::size_t DEFAULT_MAP                = 64;
inline constexpr std::size_t DEFAULT_SET                = 64;
inline constexpr std::size_t DEFAULT_UMAP               = 64;
inline constexpr std::size_t DEFAULT_LIST               = 64;

}  // namespace caps
}  // namespace pm

#endif  // PYMATCHING_TECO_CAPS_H
