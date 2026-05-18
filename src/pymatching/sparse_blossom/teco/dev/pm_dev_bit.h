// pm::dev::bit_width: C++20 std::bit_width replacement, since GCC 7.1's
// libstdc++ (the only one tecocc ships against) has no <bit> header. We
// use clang-11's __builtin_clz / __builtin_clzll.
//
// On host this header is also includable; it forwards to std::bit_width
// when available, otherwise the same builtin. Upstream PyMatching uses
// std::bit_width in tracker/radix_heap_queue.h.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_BIT_H
#define PYMATCHING_TECO_DEV_PM_DEV_BIT_H

#include <climits>
#include <cstdint>
#include <type_traits>

#ifdef __TECOCC__
    #define PM_DEV_BIT_QUAL __device__
#else
    #define PM_DEV_BIT_QUAL
#endif

namespace pm {
namespace dev {

template <typename UInt>
PM_DEV_BIT_QUAL inline int bit_width(UInt x) noexcept {
    static_assert(std::is_unsigned<UInt>::value, "bit_width requires unsigned");
    if (x == 0) return 0;
    if (sizeof(UInt) <= sizeof(unsigned int)) {
        return static_cast<int>(sizeof(unsigned int) * CHAR_BIT) -
               __builtin_clz(static_cast<unsigned int>(x));
    }
    return static_cast<int>(sizeof(unsigned long long) * CHAR_BIT) -
           __builtin_clzll(static_cast<unsigned long long>(x));
}

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_BIT_H
