// Copyright 2022 PyMatching Contributors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef PYMATCHING_FILL_MATCH_ARENA_H
#define PYMATCHING_FILL_MATCH_ARENA_H


#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#ifndef __TECOCC__
#include <algorithm>
#include <iostream>
#include <vector>
#endif

namespace pm {

/// World's simplest bulk memory owner.
///
/// Memory allocated by the arena is free'd when the arena is destructed.
template <typename T>
struct Arena {
    PM_VECTOR_OF(T *, pm::caps::DEFAULT_VEC) allocated;
    PM_VECTOR_OF(T *, pm::caps::DEFAULT_VEC) available;

    PM_DEV Arena() : allocated(), available() {
    }
    PM_DEV Arena(const Arena &) = delete;
#ifdef __TECOCC__
    PM_DEV Arena(Arena &&other)
        : allocated(pm::dev::move(other.allocated)), available(pm::dev::move(other.available)) {
    }
#else
    PM_DEV Arena(Arena &&other) : allocated(std::move(other.allocated)), available(std::move(other.available)) {
    }
#endif

    T *alloc_unconstructed() {
        if (available.empty()) {
            T *p = (T *)malloc(sizeof(T));
            allocated.push_back(p);
            available.push_back(p);
        }
        T *result = available.back();
        available.pop_back();
        return result;
    }

    T *alloc_default_constructed() {
        T *result = alloc_unconstructed();
        new (result) T();
        return result;
    }

    PM_DEV void del(T *p) {
        available.push_back(p);
        p->~T();
    }

    PM_DEV ~Arena() {
#ifdef __TECOCC__
        PM_VECTOR_OF(T *, pm::caps::DEFAULT_VEC) to_free = pm::dev::move(allocated);
        PM_VECTOR_OF(T *, pm::caps::DEFAULT_VEC) not_in_use = pm::dev::move(available);

        // Destruct the objects that were still in use.
        pm::dev::sort(to_free.begin(), to_free.end());
        pm::dev::sort(not_in_use.begin(), not_in_use.end());
#else
        PM_VECTOR_OF(T *, pm::caps::DEFAULT_VEC) to_free = std::move(allocated);
        PM_VECTOR_OF(T *, pm::caps::DEFAULT_VEC) not_in_use = std::move(available);

        // Destruct the objects that were still in use.
        std::sort(to_free.begin(), to_free.end());
        std::sort(not_in_use.begin(), not_in_use.end());
#endif
        size_t kf = 0;
        size_t kn = 0;
        while (kf < to_free.size()) {
            if (kn < not_in_use.size() && not_in_use[kn] == to_free[kf]) {
                kf++;
                kn++;
            } else {
                to_free[kf]->~T();
                kf++;
            }
        }

        // Free all allocated memory.
        for (T *v : to_free) {
            free(v);
        }
    }
};
}  // namespace pm

#endif