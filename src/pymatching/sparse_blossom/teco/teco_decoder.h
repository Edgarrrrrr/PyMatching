// Host-side entry point for the PyMatching Teco single-SPE decoder.
//
// Build conditions:
//   * Only compiled when PYMATCHING_ENABLE_TECO is defined (see CMake).
//   * Compiled by the host C++ toolchain, NOT by tecocc. It freely uses STL.
//
// Stage perf_opt adds TecoSession: commit the graph once, decode many shots.

#ifndef PYMATCHING_TECO_DECODER_H
#define PYMATCHING_TECO_DECODER_H

#include <cstdint>
#include <string>
#include <vector>

#include "pymatching/sparse_blossom/matcher/mwpm.h"
#include "pymatching/sparse_blossom/teco/teco_abi.h"

struct TecoDeviceContext;

namespace pm {
namespace teco {

struct TecoDecodeResult {
    TecoStatus status = TecoStatus::DEVICE_ERROR;
    std::vector<uint8_t> obs_crossed;
    pm::total_weight_int weight = 0;
    std::string message;
};

class TecoSession {
   public:
    static TecoSession commit(const pm::Mwpm& mwpm);
    TecoDecodeResult decode(const std::vector<uint64_t>& detection_events);
    ~TecoSession();

    TecoSession(TecoSession&& other) noexcept;
    TecoSession& operator=(TecoSession&& other) noexcept;
    TecoSession(const TecoSession&) = delete;
    TecoSession& operator=(const TecoSession&) = delete;

   private:
    TecoSession() = default;
    TecoDeviceContext* ctx_ = nullptr;
    pm::weight_int negative_weight_sum_ = 0;
    pm::obs_int negative_weight_obs_mask_ = 0;
    size_t num_observables_ = 0;
};

// One-shot convenience wrapper (backward compat).
TecoDecodeResult decode_detection_events_single_spe(
    const pm::Mwpm& mwpm,
    const std::vector<uint64_t>& detection_events);

PM_DEV const char* teco_status_name(TecoStatus status);

}  // namespace teco
}  // namespace pm

#endif  // PYMATCHING_TECO_DECODER_H
