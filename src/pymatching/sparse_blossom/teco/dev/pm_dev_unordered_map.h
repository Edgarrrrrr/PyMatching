// pm::dev::UnorderedMap<K, V, Cap>: std::unordered_map shim for device code.
//
// Backing store is the same sorted-array Map (binary search, linear shift).
// All upstream call sites in PyMatching use a tiny number of entries, so a
// real hash table is unnecessary; this keeps the implementation foolproof
// and trivially inspectable when debugging on the SPE.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_UNORDERED_MAP_H
#define PYMATCHING_TECO_DEV_PM_DEV_UNORDERED_MAP_H

#ifndef __TECOCC__
#error "pm_dev_unordered_map.h is device-only. Include pm_dev.h instead."
#endif

#include "pymatching/sparse_blossom/teco/dev/pm_dev_map.h"

namespace pm {
namespace dev {

template <typename K, typename V, ::std::size_t Cap>
using UnorderedMap = Map<K, V, Cap>;

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_UNORDERED_MAP_H
