// Host-side smoke tests for the PM_*_OF / PM_THROW / pm::dev::* veneer.
//
// On host (this TU), __TECOCC__ is not defined, so PM_VECTOR_OF(T, CAP)
// becomes std::vector<T> verbatim. The point of these tests is to lock down
// that fact: the host build of upstream PyMatching is unaffected. Device
// behaviour of the same macros is exercised later via the kernel TU.

#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#include "pymatching/sparse_blossom/teco/teco_caps.h"

#include <list>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include <gtest/gtest.h>

TEST(PmDevHostVeneer, MacrosAreStdAliasesOnHost) {
    static_assert(std::is_same<PM_VECTOR_OF(int, pm::caps::NODES_PER_GRAPH), std::vector<int>>::value,
                  "PM_VECTOR_OF must alias std::vector on host");
    static_assert(std::is_same<PM_MAP_OF(int, double, pm::caps::IMPLIED_WEIGHT_RULES),
                               std::map<int, double>>::value,
                  "PM_MAP_OF must alias std::map on host");
    static_assert(std::is_same<PM_SET_OF(int, pm::caps::NEGATIVE_DETS_PER_GRAPH),
                               std::set<int>>::value,
                  "PM_SET_OF must alias std::set on host");
    static_assert(std::is_same<PM_UMAP_OF(int, double, pm::caps::IMPLIED_WEIGHT_RULES),
                               std::unordered_map<int, double>>::value,
                  "PM_UMAP_OF must alias std::unordered_map on host");
    static_assert(std::is_same<PM_LIST_OF(int, 4), std::list<int>>::value,
                  "PM_LIST_OF must alias std::list on host");
    static_assert(std::is_same<PM_OPTIONAL(int), std::optional<int>>::value,
                  "PM_OPTIONAL must alias std::optional on host");
    SUCCEED();
}

TEST(PmDevHostVeneer, PmThrowGoesToStdException) {
    EXPECT_THROW(PM_THROW(std::invalid_argument("hi")), std::invalid_argument);
}

TEST(PmDevHostVeneer, AlgorithmAliasesForwardToStd) {
    std::vector<int> data = {3, 1, 2};
    pm::dev::sort(data.begin(), data.end());
    EXPECT_EQ(data, (std::vector<int>{1, 2, 3}));

    auto it = pm::dev::find_if(data.begin(), data.end(), [](int x) { return x == 2; });
    ASSERT_NE(it, data.end());
    EXPECT_EQ(*it, 2);

    int a = 7, b = 9;
    pm::dev::swap(a, b);
    EXPECT_EQ(a, 9);
    EXPECT_EQ(b, 7);

    int x = 5;
    int y = pm::dev::move(x);
    EXPECT_EQ(y, 5);
}
