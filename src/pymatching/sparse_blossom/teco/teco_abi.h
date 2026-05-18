// Flat POD types shared between the host adapter (built by g++/clang) and
// the device kernel (built by tecocc). This header MUST be pure C-style:
// no STL, no inline functions calling host-only code, no exceptions.

#ifndef PYMATCHING_TECO_ABI_H
#define PYMATCHING_TECO_ABI_H

#include <cstdint>

#include "pymatching/sparse_blossom/teco/teco_caps.h"

namespace pm {
namespace teco {

enum class TecoStatus : uint32_t {
    SUCCESS        = 0,
    DEVICE_ERROR   = 1,  // bad inputs detected on device
    RESOURCE_LIMIT = 2,  // graph or syndrome exceeds fixed capacities
    UNSUPPORTED    = 3,  // hit a code path the device does not yet handle
};

// Flat CSR adjacency description of pm::MatchingGraph.
//
// Edge layout:
//   edges[node_offsets[u] .. node_offsets[u+1])
// Each edge stores the neighbor node id (or TECO_BOUNDARY for a boundary
// edge), the discretised non-negative weight, and the bit-packed observable
// mask. The observable mask matches the CPU decoder's `obs_int` (uint64_t)
// representation for graphs with up to 64 observables.

struct TecoFlatEdge {
    uint64_t neighbor_node;  // TECO_BOUNDARY for a boundary edge
    uint32_t weight;
    uint64_t obs_mask;
};

struct TecoGraphHeader {
    uint64_t num_nodes;
    uint64_t num_edges;
    uint64_t num_observables;
    // Negative-weight prelude/postlude bookkeeping, copied verbatim from the
    // CPU MatchingGraph. The kernel currently does not consume these; the
    // host applies them around the kernel result.
    uint64_t negative_weight_obs_mask;
    int64_t  negative_weight_sum;
};

struct TecoKernelResult {
    uint32_t status;     // TecoStatus
    uint64_t obs_mask;   // XOR of crossed observables
    int64_t  weight;     // sum of matched edge weights
};

}  // namespace teco
}  // namespace pm

#endif  // PYMATCHING_TECO_ABI_H
