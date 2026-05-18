// pm::dev::Vector<T, Cap>: fixed-capacity, std::vector-shaped container for
// the in-place TECO port. Public API matches the subset of std::vector
// upstream PyMatching uses:
//   size, capacity, empty, operator[], at, front, back, data,
//   begin/end (random-access pointer iterators),
//   push_back(const&), push_back(&&), emplace_back, pop_back,
//   clear, reserve (no-op), resize, resize(n, value),
//   copy/move construction and assignment.
//
// Storage is an in-place T array. T must be default-constructible because
// the device has no operator new for placement construction; push_back
// therefore assigns to a pre-existing slot. Where upstream PyMatching uses
// std::vector<T> with a non-default-constructible T (currently only
// pm::PreviousWeight), the in-place port adds a small default ctor to T.
//
// Overflow (push_back beyond Cap, resize beyond Cap, pop_back on empty)
// traps the SPE. The kernel-level guard treats this as DEVICE_ERROR.

#ifndef PYMATCHING_TECO_DEV_PM_DEV_VECTOR_H
#define PYMATCHING_TECO_DEV_PM_DEV_VECTOR_H

#ifndef __TECOCC__
#error "pm_dev_vector.h is device-only. Include pm_dev.h instead."
#endif

#include <cstddef>

#include "pymatching/sparse_blossom/teco/dev/pm_dev_algorithm.h"
#include "pymatching/sparse_blossom/teco/dev/pm_dev_error.h"

namespace pm {
namespace dev {

template <typename T, ::std::size_t Cap>
class Vector {
   public:
    using value_type = T;
    using size_type = ::std::size_t;
    using iterator = T*;
    using const_iterator = const T*;
    using reference = T&;
    using const_reference = const T&;

    __device__ Vector() noexcept : size_(0) {}

    __device__ explicit Vector(size_type count) : size_(count) {
        if (count > Cap) {
            abort_kernel();
        }
    }

    __device__ Vector(size_type count, const T& value) : size_(count) {
        if (count > Cap) {
            abort_kernel();
        }
        for (size_type i = 0; i < count; ++i) {
            storage_[i] = value;
        }
    }

    __device__ Vector(const Vector& other) : size_(other.size_) {
        for (size_type i = 0; i < size_; ++i) {
            storage_[i] = other.storage_[i];
        }
    }

    __device__ Vector(Vector&& other) noexcept : size_(other.size_) {
        for (size_type i = 0; i < size_; ++i) {
            storage_[i] = pm::dev::move(other.storage_[i]);
        }
        other.size_ = 0;
    }

    __device__ Vector& operator=(const Vector& other) {
        size_ = other.size_;
        for (size_type i = 0; i < size_; ++i) {
            storage_[i] = other.storage_[i];
        }
        return *this;
    }

    __device__ Vector& operator=(Vector&& other) noexcept {
        size_ = other.size_;
        for (size_type i = 0; i < size_; ++i) {
            storage_[i] = pm::dev::move(other.storage_[i]);
        }
        other.size_ = 0;
        return *this;
    }

    __device__ size_type size() const noexcept { return size_; }
    __device__ constexpr size_type capacity() const noexcept { return Cap; }
    __device__ bool empty() const noexcept { return size_ == 0; }

    __device__ reference operator[](size_type i) { return storage_[i]; }
    __device__ const_reference operator[](size_type i) const { return storage_[i]; }

    __device__ reference at(size_type i) {
        if (i >= size_) {
            abort_kernel();
        }
        return storage_[i];
    }
    __device__ const_reference at(size_type i) const {
        if (i >= size_) {
            abort_kernel();
        }
        return storage_[i];
    }

    __device__ reference front() { return storage_[0]; }
    __device__ const_reference front() const { return storage_[0]; }
    __device__ reference back() { return storage_[size_ - 1]; }
    __device__ const_reference back() const { return storage_[size_ - 1]; }

    __device__ T* data() noexcept { return storage_; }
    __device__ const T* data() const noexcept { return storage_; }

    __device__ iterator begin() noexcept { return storage_; }
    __device__ iterator end() noexcept { return storage_ + size_; }
    __device__ const_iterator begin() const noexcept { return storage_; }
    __device__ const_iterator end() const noexcept { return storage_ + size_; }
    __device__ const_iterator cbegin() const noexcept { return storage_; }
    __device__ const_iterator cend() const noexcept { return storage_ + size_; }

    __device__ void push_back(const T& v) {
        if (size_ >= Cap) {
            abort_kernel();
        }
        storage_[size_++] = v;
    }

    __device__ void push_back(T&& v) {
        if (size_ >= Cap) {
            abort_kernel();
        }
        storage_[size_++] = pm::dev::move(v);
    }

    template <typename... Args>
    __device__ reference emplace_back(Args&&... args) {
        if (size_ >= Cap) {
            abort_kernel();
        }
        storage_[size_] = T(pm::dev::forward<Args>(args)...);
        return storage_[size_++];
    }

    __device__ void pop_back() {
        if (size_ == 0) {
            abort_kernel();
        }
        --size_;
    }

    __device__ void clear() noexcept { size_ = 0; }

    __device__ void reserve(size_type n) {
        if (n > Cap) {
            abort_kernel();
        }
    }

    __device__ void resize(size_type n) {
        if (n > Cap) {
            abort_kernel();
        }
        size_ = n;
    }

    __device__ void resize(size_type n, const T& value) {
        if (n > Cap) {
            abort_kernel();
        }
        for (size_type i = size_; i < n; ++i) {
            storage_[i] = value;
        }
        size_ = n;
    }

    __device__ iterator erase(iterator pos) {
        if (pos < storage_ || pos >= storage_ + size_) {
            abort_kernel();
        }
        for (iterator it = pos; it + 1 != storage_ + size_; ++it) {
            *it = pm::dev::move(*(it + 1));
        }
        --size_;
        return pos;
    }

   private:
    size_type size_;
    T storage_[Cap];
};

template <typename T, ::std::size_t Cap>
__device__ inline bool operator==(const Vector<T, Cap>& a, const Vector<T, Cap>& b) {
    if (a.size() != b.size()) return false;
    for (::std::size_t i = 0; i < a.size(); ++i) {
        if (!(a[i] == b[i])) return false;
    }
    return true;
}

template <typename T, ::std::size_t Cap>
__device__ inline bool operator!=(const Vector<T, Cap>& a, const Vector<T, Cap>& b) {
    return !(a == b);
}

}  // namespace dev
}  // namespace pm

#endif  // PYMATCHING_TECO_DEV_PM_DEV_VECTOR_H
