// pm::dev::Set<K, Cap>: sorted-array std::set replacement, with the subset
// of API that upstream PyMatching uses:
//   insert, erase, find, count, size, empty, clear,
//   begin/end (random-access iterator),
//   contains-style lookup via count() == 1.
//
// O(log n) lookup via std::lower_bound-style binary search, O(n) insert/erase
// (linear shift). PyMatching's set sizes are tiny (negative-weight detection
// events, observables), so n*log(n) total work stays cheap.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_SET_H
#define PYMATCHING_TECO_DEV_PM_DEV_SET_H

#ifndef __TECOCC__
#error "pm_dev_set.h is device-only. Include pm_dev.h instead."
#endif

#include <cstddef>

#include "pymatching/sparse_blossom/teco/dev/pm_dev_algorithm.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_error.h"

namespace pm {
namespace dev {

template <typename K, ::std::size_t Cap>
class Set {
   public:
    using key_type = K;
    using value_type = K;
    using size_type = ::std::size_t;
    using iterator = K*;
    using const_iterator = const K*;

    __device__ Set() noexcept : size_(0) {}

    __device__ size_type size() const noexcept { return size_; }
    __device__ bool empty() const noexcept { return size_ == 0; }
    __device__ void clear() noexcept { size_ = 0; }

    __device__ iterator begin() noexcept { return storage_; }
    __device__ iterator end() noexcept { return storage_ + size_; }
    __device__ const_iterator begin() const noexcept { return storage_; }
    __device__ const_iterator end() const noexcept { return storage_ + size_; }

    __device__ iterator find(const K& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo]) && !(storage_[lo] < key)) {
            return storage_ + lo;
        }
        return end();
    }
    __device__ const_iterator find(const K& key) const {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo]) && !(storage_[lo] < key)) {
            return storage_ + lo;
        }
        return end();
    }

    __device__ size_type count(const K& key) const {
        return find(key) == end() ? 0u : 1u;
    }

    // Returns {iter, inserted}. iter is the slot of the value after the
    // call; inserted is true iff a new slot was added.
    struct InsertResult {
        iterator first;
        bool second;
    };

    __device__ InsertResult insert(const K& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo]) && !(storage_[lo] < key)) {
            return {storage_ + lo, false};
        }
        if (size_ >= Cap) abort_kernel();
        for (size_type i = size_; i > lo; --i) {
            storage_[i] = storage_[i - 1];
        }
        storage_[lo] = key;
        ++size_;
        return {storage_ + lo, true};
    }

    __device__ InsertResult insert(K&& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo]) && !(storage_[lo] < key)) {
            return {storage_ + lo, false};
        }
        if (size_ >= Cap) abort_kernel();
        for (size_type i = size_; i > lo; --i) {
            storage_[i] = storage_[i - 1];
        }
        storage_[lo] = pm::dev::move(key);
        ++size_;
        return {storage_ + lo, true};
    }

    __device__ size_type erase(const K& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo]) && !(storage_[lo] < key)) {
            for (size_type i = lo; i + 1 < size_; ++i) {
                storage_[i] = storage_[i + 1];
            }
            --size_;
            return 1;
        }
        return 0;
    }

    __device__ iterator erase(iterator pos) {
        if (pos < storage_ || pos >= storage_ + size_) abort_kernel();
        for (iterator it = pos; it + 1 != storage_ + size_; ++it) {
            *it = pm::dev::move(*(it + 1));
        }
        --size_;
        return pos;
    }

   private:
    __device__ size_type lower_bound_index(const K& key) const {
        size_type lo = 0;
        size_type hi = size_;
        while (lo < hi) {
            size_type mid = lo + (hi - lo) / 2;
            if (storage_[mid] < key) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    size_type size_;
    K storage_[Cap];
};

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_SET_H
