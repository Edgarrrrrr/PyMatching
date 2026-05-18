// pm::dev::Map<K, V, Cap>: sorted-array std::map replacement.
//
// API surface: operator[], at, find, count, size, empty, clear,
// insert(pair), emplace(key, args...), erase(key), erase(iterator),
// begin/end (random-access iterator), range-for over the pair entries.
//
// Underlying storage is two parallel sorted arrays; iterators expose a
// reference to a tiny EntryProxy that mimics std::pair<const K, V&> well
// enough for upstream's structured-bindings + range-for usage.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_MAP_H
#define PYMATCHING_TECO_DEV_PM_DEV_MAP_H

#ifndef __TECOCC__
#error "pm_dev_map.h is device-only. Include pm_dev.h instead."
#endif

#include <cstddef>

#include "pymatching/sparse_blossom/teco/dev/pm_dev_algorithm.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_error.h"

namespace pm {
namespace dev {

template <typename K, typename V, ::std::size_t Cap>
class Map {
   public:
    using key_type = K;
    using mapped_type = V;
    using size_type = ::std::size_t;

    struct value_type {
        K first;
        V second;
    };

    using iterator = value_type*;
    using const_iterator = const value_type*;

    __device__ Map() noexcept : size_(0) {}

    __device__ size_type size() const noexcept { return size_; }
    __device__ bool empty() const noexcept { return size_ == 0; }
    __device__ void clear() noexcept { size_ = 0; }

    __device__ iterator begin() noexcept { return storage_; }
    __device__ iterator end() noexcept { return storage_ + size_; }
    __device__ const_iterator begin() const noexcept { return storage_; }
    __device__ const_iterator end() const noexcept { return storage_ + size_; }

    __device__ iterator find(const K& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo].first) && !(storage_[lo].first < key)) {
            return storage_ + lo;
        }
        return end();
    }
    __device__ const_iterator find(const K& key) const {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo].first) && !(storage_[lo].first < key)) {
            return storage_ + lo;
        }
        return end();
    }

    __device__ size_type count(const K& key) const {
        return find(key) == end() ? 0u : 1u;
    }

    __device__ V& at(const K& key) {
        iterator it = find(key);
        if (it == end()) abort_kernel();
        return it->second;
    }
    __device__ const V& at(const K& key) const {
        const_iterator it = find(key);
        if (it == end()) abort_kernel();
        return it->second;
    }

    __device__ V& operator[](const K& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo].first) && !(storage_[lo].first < key)) {
            return storage_[lo].second;
        }
        return insert_at(lo, key, V{}).second;
    }

    struct InsertResult {
        iterator first;
        bool second;
    };

    __device__ InsertResult insert(const value_type& entry) {
        size_type lo = lower_bound_index(entry.first);
        if (lo < size_ && !(entry.first < storage_[lo].first) &&
            !(storage_[lo].first < entry.first)) {
            return {storage_ + lo, false};
        }
        return {&insert_at(lo, entry.first, entry.second), true};
    }

    template <typename... Args>
    __device__ InsertResult emplace(const K& key, Args&&... args) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo].first) && !(storage_[lo].first < key)) {
            return {storage_ + lo, false};
        }
        return {&insert_at(lo, key, V(pm::dev::forward<Args>(args)...)), true};
    }

    __device__ size_type erase(const K& key) {
        size_type lo = lower_bound_index(key);
        if (lo < size_ && !(key < storage_[lo].first) && !(storage_[lo].first < key)) {
            shift_left_from(lo);
            return 1;
        }
        return 0;
    }

    __device__ iterator erase(iterator pos) {
        if (pos < storage_ || pos >= storage_ + size_) abort_kernel();
        shift_left_from(static_cast<size_type>(pos - storage_));
        return pos;
    }

   private:
    __device__ size_type lower_bound_index(const K& key) const {
        size_type lo = 0;
        size_type hi = size_;
        while (lo < hi) {
            size_type mid = lo + (hi - lo) / 2;
            if (storage_[mid].first < key) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return lo;
    }

    __device__ value_type& insert_at(size_type lo, const K& key, const V& value) {
        if (size_ >= Cap) abort_kernel();
        for (size_type i = size_; i > lo; --i) {
            storage_[i] = storage_[i - 1];
        }
        storage_[lo] = value_type{key, value};
        ++size_;
        return storage_[lo];
    }

    __device__ value_type& insert_at(size_type lo, const K& key, V&& value) {
        if (size_ >= Cap) abort_kernel();
        for (size_type i = size_; i > lo; --i) {
            storage_[i] = storage_[i - 1];
        }
        storage_[lo] = value_type{key, pm::dev::move(value)};
        ++size_;
        return storage_[lo];
    }

    __device__ void shift_left_from(size_type lo) {
        for (size_type i = lo; i + 1 < size_; ++i) {
            storage_[i] = storage_[i + 1];
        }
        --size_;
    }

    size_type size_;
    value_type storage_[Cap];
};

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_MAP_H
