// pm::dev::Optional<T>: a minimal std::optional shaped enough for the call
// sites in PyMatching (currently only flooder/detector_node.h uses it).
//
// Differences from std::optional:
//   * No exceptions. value() on an empty optional traps the SPE.
//   * No in-place placement new. T must be default-constructible; the
//     storage slot is always alive.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_OPTIONAL_H
#define PYMATCHING_TECO_DEV_PM_DEV_OPTIONAL_H

#ifndef __TECOCC__
#error "pm_dev_optional.h is device-only. Include pm_dev.h instead."
#endif

#include "pymatching/sparse_blossom/teco/dev/pm_dev_algorithm.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_error.h"

namespace pm {
namespace dev {

template <typename T>
class Optional {
   public:
    __device__ Optional() noexcept : has_(false) {}
    __device__ Optional(const T& value) : has_(true), value_(value) {}
    __device__ Optional(T&& value) : has_(true), value_(pm::dev::move(value)) {}

    __device__ Optional(const Optional& other) : has_(other.has_) {
        if (has_) value_ = other.value_;
    }
    __device__ Optional(Optional&& other) noexcept : has_(other.has_) {
        if (has_) value_ = pm::dev::move(other.value_);
        other.has_ = false;
    }
    __device__ Optional& operator=(const Optional& other) {
        has_ = other.has_;
        if (has_) value_ = other.value_;
        return *this;
    }
    __device__ Optional& operator=(Optional&& other) noexcept {
        has_ = other.has_;
        if (has_) value_ = pm::dev::move(other.value_);
        other.has_ = false;
        return *this;
    }
    __device__ Optional& operator=(const T& v) {
        has_ = true;
        value_ = v;
        return *this;
    }
    __device__ Optional& operator=(T&& v) {
        has_ = true;
        value_ = pm::dev::move(v);
        return *this;
    }

    __device__ bool has_value() const noexcept { return has_; }
    __device__ explicit operator bool() const noexcept { return has_; }

    __device__ T& value() {
        if (!has_) abort_kernel();
        return value_;
    }
    __device__ const T& value() const {
        if (!has_) abort_kernel();
        return value_;
    }

    __device__ T& operator*() { return value_; }
    __device__ const T& operator*() const { return value_; }
    __device__ T* operator->() { return &value_; }
    __device__ const T* operator->() const { return &value_; }

    __device__ void reset() noexcept { has_ = false; }

    template <typename... Args>
    __device__ T& emplace(Args&&... args) {
        value_ = T(pm::dev::forward<Args>(args)...);
        has_ = true;
        return value_;
    }

   private:
    bool has_;
    T value_;
};

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_OPTIONAL_H
