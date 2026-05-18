// Device-side error sink for PM_THROW.
//
// PyMatching's CPU decoder uses `throw std::invalid_argument(...)` for input
// validation. tecocc rejects throw/try/catch outright. We swap those sites
// for PM_THROW(EX), which on device:
//   1. Stashes a short string identifier of the offending expression in a
//      static device-side buffer for diagnostics.
//   2. Calls __builtin_trap(), which is `[[noreturn]]` from clang-11's
//      perspective so the compiler is happy to skip the value-return.
//
// In scope (valid surface-code shots, well-formed graphs) these traps never
// fire. If they do, the SDAA runtime returns a kernel error which the host
// adapter converts to a TecoStatus::DEVICE_ERROR.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_ERROR_H
#define PYMATCHING_TECO_DEV_PM_DEV_ERROR_H

#ifndef __TECOCC__
#error "pm_dev_error.h is device-only. Include pm_dev.h instead."
#endif

#include <cstddef>

namespace pm {
namespace dev {

struct ErrorState {
    int set;
    const char* message;
};

__device__ inline ErrorState& error_state() {
    extern __device__ ErrorState pm_dev_error_state;
    return pm_dev_error_state;
}

__device__ inline void set_error(const char* message) {
    ErrorState& s = error_state();
    s.set = 1;
    s.message = message;
}

__device__ inline bool error_is_set() {
    return error_state().set != 0;
}

__device__ inline void clear_error() {
    ErrorState& s = error_state();
    s.set = 0;
    s.message = nullptr;
}

[[noreturn]] __device__ inline void abort_kernel() {
    __builtin_trap();
}

}  // namespace dev
}  // namespace pm

// Storage for `error_state()` lives in each tecocc-linked TU that may execute
// PM_THROW (see teco_decode_kernel.scpp / teco_leaves_device.scpp).  A prior
// attempt used a file-scope `pm_dev_error_state` outside namespace pm::dev,
// which did not satisfy the `extern` inside `error_state()`.

#endif  // PYMATCHING_TECO_DEV_PM_DEV_ERROR_H
