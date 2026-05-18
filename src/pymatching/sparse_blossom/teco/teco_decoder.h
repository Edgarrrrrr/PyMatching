// Host-side entry point for the PyMatching Teco single-SPE decoder.
//
// Build conditions:
//   * Only compiled when PYMATCHING_ENABLE_TECO is defined (see CMake).
//   * Compiled by the host C++ toolchain, NOT by tecocc. It freely uses STL.
//
// The function takes a CPU `pm::Mwpm` (which already owns the fixed
// MatchingGraph produced by UserGraph::to_mwpm), snapshots the graph into a
// flat POD layout, copies it to device memory via the tecocc-built runtime
// helper, launches the single-SPE kernel, and returns the result.

#ifndef PYMATCHING_TECO_DECODER_H
#define PYMATCHING_TECO_DECODER_H

#include <cstdint>
#include <string>
#include <vector>

#include "pymatching/sparse_blossom/matcher/mwpm.h"
#include "pymatching/sparse_blossom/teco/teco_abi.h"

namespace pm {
namespace teco {

struct TecoDecodeResult {
    TecoStatus status = TecoStatus::DEVICE_ERROR;
    std::vector<uint8_t> obs_crossed;
    pm::total_weight_int weight = 0;
    std::string message;
};

// Run the device decoder for the given detection events. The Mwpm is only
// inspected (its MatchingGraph is snapshotted); the CPU state machine is not
// touched.
TecoDecodeResult decode_detection_events_single_spe(
    const pm::Mwpm& mwpm,
    const std::vector<uint64_t>& detection_events);

// Human-readable name for the kernel status code; used in test diagnostics.
PM_DEV const char* teco_status_name(TecoStatus status);

}  // namespace teco
}  // namespace pm

#endif  // PYMATCHING_TECO_DECODER_H
