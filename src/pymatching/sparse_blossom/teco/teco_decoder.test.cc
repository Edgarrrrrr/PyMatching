// Teco decoder tests: smoke tests (stage 1/7) and differential tier-1 tests
// (stage 8) that compare device kernel results against the CPU decoder.

#include "pymatching/sparse_blossom/teco/teco_decoder.h"

#include <array>
#include <cstdio>
#include <string>
#include <sys/wait.h>
#include <vector>

#include <gtest/gtest.h>

#include "pymatching/sparse_blossom/driver/mwpm_decoding.h"
#include "pymatching/sparse_blossom/flooder/graph.h"
#include "pymatching/sparse_blossom/flooder/graph_flooder.h"
#include "pymatching/sparse_blossom/matcher/mwpm.h"

namespace {

PM_DEV pm::Mwpm make_line_chain_mwpm() {
    PM_DEV pm::MatchingGraph graph(3, 2);
    graph.add_edge(0, 1, 2, {0}, {});
    graph.add_edge(1, 2, 2, {1}, {});
    return pm::Mwpm(pm::GraphFlooder(std::move(graph)));
}

}  // namespace

PM_DEV TEST(TecoDecoder, EmptySyndromeReturnsSuccess) {
    auto mwpm = make_line_chain_mwpm();
    auto result = pm::teco::decode_detection_events_single_spe(mwpm, {});
    EXPECT_EQ(result.status, pm::teco::TecoStatus::SUCCESS)
        << "kernel said: " << result.message;
    PM_DEV EXPECT_EQ(result.weight, 0);
    PM_DEV ASSERT_EQ(result.obs_crossed.size(), 2u);
    PM_DEV EXPECT_EQ(result.obs_crossed[0], 0);
    PM_DEV EXPECT_EQ(result.obs_crossed[1], 0);
}

PM_DEV TEST(TecoDecoder, LineChainD3DecodesCorrectly) {
    auto mwpm = make_line_chain_mwpm();
    auto result = pm::teco::decode_detection_events_single_spe(mwpm, {0, 2});
    EXPECT_EQ(result.status, pm::teco::TecoStatus::SUCCESS)
        << "kernel said: " << result.message;
    // Detection events at nodes 0 and 2 on a 3-node line chain:
    // Matching path traverses edges 0-1 (obs 0x1) and 1-2 (obs 0x2).
    // obs_crossed = {1, 1}, weight = 4.
    PM_DEV ASSERT_EQ(result.obs_crossed.size(), 2u);
    PM_DEV EXPECT_EQ(result.obs_crossed[0], 1);
    PM_DEV EXPECT_EQ(result.obs_crossed[1], 1);
    PM_DEV EXPECT_EQ(result.weight, 4);
}

TEST(TecoLeaves, SmokeBinaryRuns) {
    const char* bin = PYMATCHING_TECO_LEAVES_SMOKE;
    FILE* pipe = popen(bin, "r");
    ASSERT_NE(pipe, nullptr);
    std::string output;
    std::array<char, 512> buf{};
    while (fgets(buf.data(), static_cast<int>(buf.size()), pipe) != nullptr) {
        output += buf.data();
    }
    int st = pclose(pipe);
    ASSERT_TRUE(WIFEXITED(st));
    EXPECT_EQ(WEXITSTATUS(st), 0);

    std::string trimmed = output;
    while (!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r')) {
        trimmed.pop_back();
    }
    std::string last_line = trimmed;
    const size_t r = last_line.rfind('\n');
    if (r != std::string::npos) {
        last_line = last_line.substr(r + 1);
    }
    EXPECT_NE(last_line.find("PASS"), std::string::npos) << "last_line=" << last_line << " full=\n"
                                                         << output;
}

TEST(TecoMatcher, SmokeBinaryRuns) {
    const char* bin = PYMATCHING_TECO_MATCHER_SMOKE;
    FILE* pipe = popen(bin, "r");
    ASSERT_NE(pipe, nullptr);
    std::string output;
    std::array<char, 512> buf{};
    while (fgets(buf.data(), static_cast<int>(buf.size()), pipe) != nullptr) {
        output += buf.data();
    }
    int st = pclose(pipe);
    ASSERT_TRUE(WIFEXITED(st));
    EXPECT_EQ(WEXITSTATUS(st), 0);

    std::string trimmed = output;
    while (!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r')) {
        trimmed.pop_back();
    }
    std::string last_line = trimmed;
    const size_t r = last_line.rfind('\n');
    if (r != std::string::npos) {
        last_line = last_line.substr(r + 1);
    }
    EXPECT_NE(last_line.find("PASS"), std::string::npos) << "last_line=" << last_line << " full=\n"
                                                         << output;
}

TEST(TecoDriver, SmokeBinaryRuns) {
    const char* bin = PYMATCHING_TECO_DRIVER_SMOKE;
    FILE* pipe = popen(bin, "r");
    ASSERT_NE(pipe, nullptr);
    std::string output;
    std::array<char, 512> buf{};
    while (fgets(buf.data(), static_cast<int>(buf.size()), pipe) != nullptr) {
        output += buf.data();
    }
    int st = pclose(pipe);
    ASSERT_TRUE(WIFEXITED(st));
    EXPECT_EQ(WEXITSTATUS(st), 0);

    std::string trimmed = output;
    while (!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r')) {
        trimmed.pop_back();
    }
    std::string last_line = trimmed;
    const size_t r = last_line.rfind('\n');
    if (r != std::string::npos) {
        last_line = last_line.substr(r + 1);
    }
    EXPECT_NE(last_line.find("PASS"), std::string::npos) << "last_line=" << last_line << " full=\n"
                                                         << output;
}

TEST(TecoFlooder, SmokeBinaryRuns) {
    const char* bin = PYMATCHING_TECO_FLOODER_SMOKE;
    FILE* pipe = popen(bin, "r");
    ASSERT_NE(pipe, nullptr);
    std::string output;
    std::array<char, 512> buf{};
    while (fgets(buf.data(), static_cast<int>(buf.size()), pipe) != nullptr) {
        output += buf.data();
    }
    int st = pclose(pipe);
    ASSERT_TRUE(WIFEXITED(st));
    EXPECT_EQ(WEXITSTATUS(st), 0);

    std::string trimmed = output;
    while (!trimmed.empty() && (trimmed.back() == '\n' || trimmed.back() == '\r')) {
        trimmed.pop_back();
    }
    std::string last_line = trimmed;
    const size_t r = last_line.rfind('\n');
    if (r != std::string::npos) {
        last_line = last_line.substr(r + 1);
    }
    EXPECT_NE(last_line.find("PASS"), std::string::npos) << "last_line=" << last_line << " full=\n"
                                                         << output;
}

// ---------------------------------------------------------------------------
// TecoTier1: differential gtest — CPU vs device kernel, 0 mismatches required.
// ---------------------------------------------------------------------------

namespace {

struct Tier1Edge {
    size_t u;
    size_t v;
    pm::signed_weight_int weight;
    std::vector<size_t> observables;
};

struct Tier1BoundaryEdge {
    size_t node;
    pm::signed_weight_int weight;
};

struct Tier1Shot {
    std::vector<uint64_t> detection_events;
};

void run_differential(
    const char* label,
    size_t num_nodes,
    size_t num_observables,
    const std::vector<Tier1Edge>& edges,
    const std::vector<Tier1BoundaryEdge>& boundary_edges,
    const std::vector<Tier1Shot>& shots) {
    for (size_t si = 0; si < shots.size(); si++) {
        SCOPED_TRACE(std::string(label) + " shot[" + std::to_string(si) + "]");
        const auto& dets = shots[si].detection_events;

        // CPU decode
        pm::MatchingGraph cpu_graph(num_nodes, num_observables);
        for (const auto& e : edges)
            cpu_graph.add_edge(e.u, e.v, e.weight, e.observables, {});
        for (const auto& b : boundary_edges)
            cpu_graph.add_boundary_edge(b.node, b.weight, {}, {});
        pm::Mwpm cpu_mwpm(pm::GraphFlooder(std::move(cpu_graph)));
        std::vector<uint8_t> cpu_obs(num_observables, 0);
        pm::total_weight_int cpu_weight = 0;
        pm::decode_detection_events(cpu_mwpm, dets, cpu_obs.data(), cpu_weight, false);

        // Device decode
        pm::MatchingGraph dev_graph(num_nodes, num_observables);
        for (const auto& e : edges)
            dev_graph.add_edge(e.u, e.v, e.weight, e.observables, {});
        for (const auto& b : boundary_edges)
            dev_graph.add_boundary_edge(b.node, b.weight, {}, {});
        pm::Mwpm dev_mwpm(pm::GraphFlooder(std::move(dev_graph)));
        auto teco_result = pm::teco::decode_detection_events_single_spe(dev_mwpm, dets);

        // Verify
        ASSERT_EQ(teco_result.status, pm::teco::TecoStatus::SUCCESS)
            << "kernel said: " << teco_result.message;
        ASSERT_EQ(teco_result.obs_crossed.size(), num_observables);
        for (size_t i = 0; i < num_observables; i++) {
            EXPECT_EQ(teco_result.obs_crossed[i], cpu_obs[i])
                << "obs mismatch at index " << i;
        }
        EXPECT_EQ(teco_result.weight, cpu_weight);
    }
}

}  // namespace

TEST(TecoTier1, LineChainD3) {
    run_differential(
        "line_chain_d3", 3, 2,
        {{0, 1, 4, {0}}, {1, 2, 6, {1}}},
        {},
        {{{0, 2}}, {{0, 1}}, {{1, 2}}, {{}}});
}

TEST(TecoTier1, LineChainD5) {
    run_differential(
        "line_chain_d5", 5, 4,
        {{0, 1, 2, {0}}, {1, 2, 2, {1}}, {2, 3, 2, {2}}, {3, 4, 2, {3}}},
        {},
        {{{0, 4}}, {{1, 3}}, {{0, 2}}, {{0, 1, 2, 3}}, {{}}});
}

TEST(TecoTier1, Bypass) {
    run_differential(
        "bypass", 4, 4,
        {{0, 1, 2, {0}}, {1, 2, 2, {1}}, {2, 3, 2, {2}}, {0, 3, 20, {3}}},
        {},
        {{{0, 3}}, {{0, 1}}, {{1, 2}}, {{}}});
}

TEST(TecoTier1, DisjointMultiPair) {
    run_differential(
        "disjoint_multi_pair", 6, 3,
        {{0, 1, 2, {0}}, {2, 3, 2, {1}}, {4, 5, 2, {2}}},
        {},
        {{{0, 1, 2, 3}}, {{0, 1, 2, 3, 4, 5}}, {{0, 1}}, {{}}});
}

TEST(TecoTier1, BoundaryPair) {
    run_differential(
        "boundary_pair", 3, 2,
        {{0, 1, 6, {0}}, {1, 2, 6, {1}}},
        {{0, 2}, {2, 2}},
        {{{0}}, {{2}}, {{0, 2}}, {{}}});
}

TEST(TecoTier1, SmallGrid) {
    run_differential(
        "small_grid", 6, 8,
        {{0, 1, 2, {0}},
         {1, 2, 2, {1}},
         {3, 4, 2, {2}},
         {4, 5, 2, {3}},
         {0, 3, 10, {4}},
         {1, 4, 6, {5}},
         {2, 5, 14, {6}},
         {0, 5, 30, {7}}},
        {},
        {{{0, 5}}, {{1, 4}}, {{0, 1, 4, 5}}, {{}}});
}
