// extern "C" boundary between the host adapter (g++/clang TU) and the
// host-side runtime built by tecocc. Only flat POD pointers are allowed
// to cross this boundary.

#ifndef PYMATCHING_TECO_RUNTIME_API_H
#define PYMATCHING_TECO_RUNTIME_API_H

#include <cstdint>

#include "pymatching/sparse_blossom/teco/teco_abi.h"

#ifdef __cplusplus
extern "C" {
#endif

// Returns a TecoStatus value cast to uint32_t.
uint32_t pymatching_teco_decode_host(
    const pm::teco::TecoGraphHeader* graph,
    const uint64_t* node_offsets,         // length num_nodes + 1
    const pm::teco::TecoFlatEdge* edges,  // length num_edges
    const uint64_t* detection_events,
    uint64_t num_detection_events,
    pm::teco::TecoKernelResult* result);

#ifdef __cplusplus
}
#endif

#endif  // PYMATCHING_TECO_RUNTIME_API_H
