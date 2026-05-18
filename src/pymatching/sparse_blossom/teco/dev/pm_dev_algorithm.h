// Device replacements for the std::<algorithm> primitives that PyMatching's
// CPU decoder uses (sort, find_if, swap, move, forward, fill, copy).
//
// Implementations are intentionally simple: insertion sort (good enough for
// the small fixed capacities the device uses), straightforward loop-based
// find_if, value-type swap, and the usual std::move / std::forward type
// trickery (which clang-11 implements via header-only templates that do
// not need a host runtime).

#ifndef PYMATCHING_TECO_DEV_PM_DEV_ALGORITHM_H
#define PYMATCHING_TECO_DEV_PM_DEV_ALGORITHM_H

#ifndef __TECOCC__
#error "pm_dev_algorithm.h is device-only. Include pm_dev.h instead."
#endif

#include <cstddef>
#include <type_traits>

namespace pm {
namespace dev {

template <typename T>
__device__ inline typename std::remove_reference<T>::type&& move(T&& v) noexcept {
    return static_cast<typename std::remove_reference<T>::type&&>(v);
}

template <typename T>
__device__ inline T&& forward(typename std::remove_reference<T>::type& v) noexcept {
    return static_cast<T&&>(v);
}

template <typename T>
__device__ inline T&& forward(typename std::remove_reference<T>::type&& v) noexcept {
    return static_cast<T&&>(v);
}

template <typename T>
__device__ inline void swap(T& a, T& b) noexcept {
    T tmp = pm::dev::move(a);
    a = pm::dev::move(b);
    b = pm::dev::move(tmp);
}

template <typename It, typename Predicate>
__device__ inline It find_if(It first, It last, Predicate pred) {
    for (; first != last; ++first) {
        if (pred(*first)) {
            return first;
        }
    }
    return last;
}

template <typename It, typename Compare>
__device__ inline void sort(It first, It last, Compare cmp) {
    // Insertion sort. The container sizes the upstream decoder hands us are
    // dozens of elements at most (typically negative-weight detection events
    // or implied-weight rules), so this is correct and predictable.
    for (It i = first + (first == last ? 0 : 1); i < last; ++i) {
        auto key = pm::dev::move(*i);
        It j = i;
        while (j > first && cmp(key, *(j - 1))) {
            *j = pm::dev::move(*(j - 1));
            --j;
        }
        *j = pm::dev::move(key);
    }
}

template <typename It>
__device__ inline void sort(It first, It last) {
    pm::dev::sort(first, last, [](const auto& a, const auto& b) { return a < b; });
}

template <typename T>
__device__ inline const T& min(const T& a, const T& b) {
    return a < b ? a : b;
}

template <typename T>
__device__ inline const T& max(const T& a, const T& b) {
    return b < a ? a : b;
}

template <typename It, typename T>
__device__ inline void fill(It first, It last, const T& value) {
    for (; first != last; ++first) {
        *first = value;
    }
}

template <typename InIt, typename OutIt>
__device__ inline OutIt copy(InIt first, InIt last, OutIt out) {
    for (; first != last; ++first, ++out) {
        *out = *first;
    }
    return out;
}

template <typename It>
__device__ inline ::std::size_t distance(It first, It last) {
    return static_cast<::std::size_t>(last - first);
}

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_ALGORITHM_H
