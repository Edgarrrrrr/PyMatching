// pm::dev::List<T, Cap>: std::list shim for device code.
//
// PyMatching's only list usage is in driver/user_graph.cc, which runs on
// the host and never enters device code. We still need the header to exist
// so the macro expansion is well-formed when device TUs transitively see a
// std::list<T> member declaration (none today, but kept for symmetry).
//
// Implementation: it is just an alias of pm::dev::Vector so the API set
// (size, empty, push_back, begin/end, range-for) lines up. Splicing /
// iterator stability are not provided because nothing on the device path
// needs them.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_LIST_H
#define PYMATCHING_TECO_DEV_PM_DEV_LIST_H

#ifndef __TECOCC__
#error "pm_dev_list.h is device-only. Include pm_dev.h instead."
#endif

#include "pymatching/sparse_blossom/teco/dev/pm_dev_vector.h"

namespace pm {
namespace dev {

template <typename T, ::std::size_t Cap>
using List = Vector<T, Cap>;

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_LIST_H
