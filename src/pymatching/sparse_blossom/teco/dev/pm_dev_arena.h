// pm::dev::Arena<T, Cap>: device replacement for pm::Arena<T>.
//
// Upstream pm::Arena uses malloc + placement new + explicit dtor calls,
// which tecocc rejects ("no operator new for device"). The device version
// is a fixed-capacity slab pool:
//   * Slot storage is T[Cap], default-constructed once at Arena ctor time.
//   * alloc_unconstructed/alloc_default_constructed hands out the next
//     unused slot, or pops one off a free list when slots have been
//     returned via del().
//   * del() just pushes the slot back onto the free list; the slot's
//     dtor is NOT called (slots live the whole kernel).
//   * `allocated.size()` returns the high-water mark of slots ever handed
//     out (matches upstream semantics: PyMatching uses this to detect
//     leaks after a decode).
//   * `available.size()` returns the number currently free.
//   The CPU upstream invariant "allocated.size() == available.size() means
//   nothing is in use" is preserved.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_ARENA_H
#define PYMATCHING_TECO_DEV_PM_DEV_ARENA_H

#ifndef __TECOCC__
#error "pm_dev_arena.h is device-only. Include pm_dev.h instead."
#endif

#include <cstddef>

#include "pymatching/sparse_blossom/teco/dev/pm_dev_error.h"

namespace pm {
namespace dev {

// Counter exposing size() so upstream code that writes
// `arena.allocated.size()` works on both host (vector<T*>::size()) and
// device (this counter's size()).
struct ArenaSizeProxy {
    ::std::size_t value;
    __device__ ::std::size_t size() const noexcept { return value; }
    __device__ bool empty() const noexcept { return value == 0; }
};

template <typename T, ::std::size_t Cap>
struct Arena {
    T storage_[Cap];
    ::std::size_t free_list_[Cap];

    // `allocated.size()` and `available.size()` are read by upstream code
    // to detect un-freed slots after a decode. We keep them as nested
    // structs so the dotted access pattern matches the std::vector layout.
    ArenaSizeProxy allocated;
    ArenaSizeProxy available;

    __device__ Arena() : allocated{0}, available{0} {}

    Arena(const Arena&) = delete;

    __device__ Arena(Arena&& other) noexcept : allocated{other.allocated.value}, available{other.available.value} {
        for (::std::size_t i = 0; i < other.allocated.value; ++i) {
            storage_[i] = pm::dev::move(other.storage_[i]);
        }
        for (::std::size_t i = 0; i < other.available.value; ++i) {
            free_list_[i] = other.free_list_[i];
        }
        other.allocated.value = 0;
        other.available.value = 0;
    }

    __device__ void clear() {
        available.value = 0;
        allocated.value = 0;
    }

    __device__ T* alloc_unconstructed() {
        if (available.value > 0) {
            ::std::size_t idx = free_list_[--available.value];
            return &storage_[idx];
        }
        if (allocated.value >= Cap) {
            abort_kernel();
        }
        ::std::size_t idx = allocated.value++;
        return &storage_[idx];
    }

    // After arena.clear() or del(), slots carry stale state from a
    // previous decode (non-empty vectors, dangling pointers inside
    // GraphFillRegion, etc.).  We always placement-new a fresh T() so
    // callers (e.g. create_detection_event) see a properly
    // default-constructed object.
    __device__ T* alloc_default_constructed() {
        T* slot;
        if (available.value > 0) {
            ::std::size_t idx = free_list_[--available.value];
            slot = &storage_[idx];
        } else {
            if (allocated.value >= Cap) {
                abort_kernel();
            }
            slot = &storage_[allocated.value++];
        }
        new (slot) T();
        return slot;
    }

    __device__ void del(T* p) {
        if (p < storage_ || p >= storage_ + Cap) {
            abort_kernel();
        }
        if (available.value >= Cap) {
            abort_kernel();
        }
        ::std::size_t idx = static_cast<::std::size_t>(p - storage_);
        free_list_[available.value++] = idx;
        // Slot's dtor intentionally not called: storage_ slots live the
        // whole Arena lifetime.
    }
};

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_ARENA_H
