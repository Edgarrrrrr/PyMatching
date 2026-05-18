// extern "C" boundary between the host adapter (g++/clang TU) and the
// host-side runtime built by tecocc. Only flat POD pointers are allowed
// to cross this boundary.

#ifndef PYMATCHING_TECO_RUNTIME_API_H
#define PYMATCHING_TECO_RUNTIME_API_H

#include <cstdint>

#include "pymatching/sparse_blossom/teco/teco_abi.h"

// Opaque handle owning device-side graph buffers and the persistent
// pm::Mwpm slot. Lives across many decode calls.
typedef struct TecoDeviceContext TecoDeviceContext;

#ifdef __cplusplus
extern "C" {
#endif

// Legacy one-shot API (kept for backward compat).
uint32_t pymatching_teco_decode_host(
    const pm::teco::TecoGraphHeader* graph,
    const uint64_t* node_offsets,
    const pm::teco::TecoFlatEdge* edges,
    const uint64_t* detection_events,
    uint64_t num_detection_events,
    pm::teco::TecoKernelResult* result);

// Persistent-context API: commit graph once, decode many shots.
uint32_t pymatching_teco_context_create(
    const pm::teco::TecoGraphHeader* graph,
    const uint64_t* node_offsets,
    const pm::teco::TecoFlatEdge* edges,
    TecoDeviceContext** out_ctx);

uint32_t pymatching_teco_context_decode(
    TecoDeviceContext* ctx,
    const uint64_t* detection_events,
    uint64_t num_detection_events,
    pm::teco::TecoKernelResult* result);

void pymatching_teco_context_destroy(TecoDeviceContext* ctx);

#ifdef __cplusplus
}
#endif

#endif  // PYMATCHING_TECO_RUNTIME_API_H
