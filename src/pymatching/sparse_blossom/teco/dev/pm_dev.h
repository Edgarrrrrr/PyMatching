// PM_DEV / PM_THROW / PM_*_OF macro veneer for the in-place TECO port.
//
// Host build (PYMATCHING_ENABLE_TECO=OFF, or any TU not compiled by tecocc):
//   __TECOCC__ is not defined.
//   PM_DEV          -> empty
//   PM_VECTOR_OF(T) -> std::vector<T>
//   PM_THROW(EX)    -> throw EX
//   ... behaviour is byte-equivalent to upstream PyMatching.
//
// Device build (TU compiled by tecocc):
//   __TECOCC__ is auto-defined by tecocc/clang-11.
//   PM_DEV          -> __device__
//   PM_VECTOR_OF(T) -> pm::dev::Vector<T, Cap>
//   PM_THROW(EX)    -> trap; sets a kernel-level error flag.
//   ...
//
// Capacity tags (the second macro argument) come from teco/teco_caps.h. On
// the host they are ignored; on the device they pick the fixed slot count.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_H
#define PYMATCHING_TECO_DEV_PM_DEV_H

#include <cstddef>
#include <cstdint>

#include "pymatching/sparse_blossom/teco/teco_caps.h"

#ifdef __TECOCC__
    #define PM_DEV __device__
#else
    #define PM_DEV
#endif

#ifndef __TECOCC__

#include <algorithm>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pm {
namespace dev {

using std::distance;
using std::find_if;
using std::forward;
using std::move;
using std::sort;
using std::swap;

}
}

#define PM_VECTOR_OF(T, CAP)         ::std::vector<T>
#define PM_MAP_OF(K, V, CAP)         ::std::map<K, V>
#define PM_SET_OF(K, CAP)            ::std::set<K>
#define PM_UMAP_OF(K, V, CAP)        ::std::unordered_map<K, V>
#define PM_LIST_OF(T, CAP)           ::std::list<T>
#define PM_OPTIONAL(T)               ::std::optional<T>
#define PM_ARENA(T, CAP)             ::pm::Arena<T>

#define PM_THROW(EX) do { throw EX; } while (0)
#define PM_STRINGSTREAM ::std::stringstream

#else

#include "pymatching/sparse_blossom/teco/dev/pm_dev_algorithm.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_error.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_list.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_map.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_optional.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_set.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_unordered_map.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_vector.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_bit.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_arena.h"

#define PM_VECTOR_OF(T, CAP)         ::pm::dev::Vector<T, CAP>
#define PM_MAP_OF(K, V, CAP)         ::pm::dev::Map<K, V, CAP>
#define PM_SET_OF(K, CAP)            ::pm::dev::Set<K, CAP>
#define PM_UMAP_OF(K, V, CAP)        ::pm::dev::UnorderedMap<K, V, CAP>
#define PM_LIST_OF(T, CAP)           ::pm::dev::List<T, CAP>
#define PM_OPTIONAL(T)               ::pm::dev::Optional<T>
#define PM_ARENA(T, CAP)             ::pm::dev::Arena<T, CAP>

#define PM_THROW(EX)                                                          \
    do {                                                                      \
        ::pm::dev::set_error(#EX);                                            \
        ::pm::dev::abort_kernel();                                            \
    } while (0)

// Device stub for std::stringstream: lets PyMatching's diagnostic
// "build a message then throw" pattern compile on device. Runtime is dead
// code because PM_THROW stringifies its argument at preprocess time -- the
// stub's operator<< and str() are never actually called.
namespace pm {
namespace dev {

struct StringStreamStub {
    PM_DEV StringStreamStub() {}
    template <typename T>
    PM_DEV StringStreamStub& operator<<(const T&) { return *this; }
    PM_DEV const char* str() const { return ""; }
};

}  // namespace dev
}  // namespace pm

#define PM_STRINGSTREAM ::pm::dev::StringStreamStub

#endif

#endif
