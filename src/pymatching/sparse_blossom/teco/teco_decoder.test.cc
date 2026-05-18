// Teco decoder tests: smoke tests (stage 1/7), differential tier-1 tests
// (stage 8), and surface-code DEM differential tests (stage 9).

#include "pymatching/sparse_blossom/teco/teco_decoder.h"

#include <array>
#include <cstdio>
#include <random>
#include <string>
#include <sys/wait.h>
#include <vector>

#include <gtest/gtest.h>

#include "pymatching/sparse_blossom/driver/mwpm_decoding.h"
#include "pymatching/sparse_blossom/flooder/graph.h"
#include "pymatching/sparse_blossom/flooder/graph_flooder.h"
#include "pymatching/sparse_blossom/matcher/mwpm.h"
#include "stim.h"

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

// ---------------------------------------------------------------------------
// TecoDiffSurfaceCode: Stim surface-code DEM differential test (stage 9).
// For each (d, p) combination, generate a rotated surface-code DEM, sample
// shots, and verify that the device kernel produces identical obs_crossed
// and weight to the CPU decoder.
// ---------------------------------------------------------------------------

namespace {

struct SurfaceCodeShotSet {
    stim::DetectorErrorModel dem;
    std::vector<std::vector<uint64_t>> shots;
};

SurfaceCodeShotSet generate_surface_code_shots(
    uint32_t distance, double physical_error_rate, size_t num_shots, uint64_t seed) {
    stim::CircuitGenParameters params(distance, distance, "rotated_memory_z");
    params.after_clifford_depolarization = physical_error_rate;
    auto gen = stim::generate_surface_code_circuit(params);
    auto dem = stim::circuit_to_dem(gen.circuit);

    std::mt19937_64 rng(seed);
    stim::DemSampler<stim::MAX_BITWORD_WIDTH> sampler(
        stim::DetectorErrorModel(dem), std::move(rng), num_shots);
    sampler.resample(false);

    std::vector<std::vector<uint64_t>> shots;
    shots.reserve(num_shots);
    for (size_t s = 0; s < num_shots; s++) {
        std::vector<uint64_t> dets;
        for (uint64_t d = 0; d < sampler.num_detectors; d++) {
            if (sampler.det_buffer[d][s]) {
                dets.push_back(d);
            }
        }
        shots.push_back(std::move(dets));
    }
    return {std::move(dem), std::move(shots)};
}

void run_surface_code_differential(
    uint32_t distance, double physical_error_rate, size_t num_shots, uint64_t seed) {
    auto data = generate_surface_code_shots(distance, physical_error_rate, num_shots, seed);
    const pm::weight_int num_distinct_weights = 10000;
    auto mwpm = pm::detector_error_model_to_mwpm(data.dem, num_distinct_weights);
    size_t num_nodes = mwpm.flooder.graph.nodes.size();
    size_t num_obs = mwpm.flooder.graph.num_observables;

    ASSERT_LE(num_nodes, pm::teco::TECO_MAX_NODES)
        << "d=" << distance << " p=" << physical_error_rate
        << " produced " << num_nodes << " nodes, exceeds TECO_MAX_NODES="
        << pm::teco::TECO_MAX_NODES;

    for (size_t si = 0; si < data.shots.size(); si++) {
        SCOPED_TRACE(
            "d=" + std::to_string(distance) +
            " p=" + std::to_string(physical_error_rate) +
            " shot[" + std::to_string(si) + "]" +
            " dets=" + std::to_string(data.shots[si].size()));
        const auto& dets = data.shots[si];

        // Device decode (reads from mwpm, no mutation).
        auto teco_result = pm::teco::decode_detection_events_single_spe(mwpm, dets);
        ASSERT_NE(teco_result.status, pm::teco::TecoStatus::UNSUPPORTED)
            << "kernel returned UNSUPPORTED: " << teco_result.message;
        ASSERT_EQ(teco_result.status, pm::teco::TecoStatus::SUCCESS)
            << "kernel error: " << teco_result.message;

        // CPU decode (mutates then resets mwpm state internally).
        auto cpu_result = pm::decode_detection_events_for_up_to_64_observables(
            mwpm, dets, /*edge_correlations=*/false);

        // Compare obs_crossed.  Both use the same discretisation, so exact
        // match is expected.  Tolerance note: the weight discretisation is
        // identical between CPU and device because the same MatchingGraph
        // (same integer weights) is used; therefore we assert exact equality.
        ASSERT_EQ(teco_result.obs_crossed.size(), num_obs);
        uint64_t cpu_obs_mask = cpu_result.obs_mask;
        for (size_t i = 0; i < num_obs; i++) {
            uint8_t cpu_bit = (cpu_obs_mask >> i) & 1u;
            EXPECT_EQ(teco_result.obs_crossed[i], cpu_bit)
                << "obs mismatch at index " << i;
        }
        EXPECT_EQ(teco_result.weight, cpu_result.weight)
            << "weight mismatch";
    }
}

}  // namespace

TEST(TecoDiffSurfaceCode, D3) {
    const double error_rates[] = {1e-3, 3e-3, 1e-2};
    for (double p : error_rates) {
        SCOPED_TRACE("p=" + std::to_string(p));
        run_surface_code_differential(3, p, 200, /*seed=*/300 + static_cast<uint64_t>(p * 1e6));
    }
}

TEST(TecoDiffSurfaceCode, D5) {
    const double error_rates[] = {1e-3, 3e-3, 1e-2};
    for (double p : error_rates) {
        SCOPED_TRACE("p=" + std::to_string(p));
        run_surface_code_differential(5, p, 200, /*seed=*/500 + static_cast<uint64_t>(p * 1e6));
    }
}

TEST(TecoDiffSurfaceCode, D7) {
    const double error_rates[] = {1e-3, 3e-3, 1e-2};
    for (double p : error_rates) {
        SCOPED_TRACE("p=" + std::to_string(p));
        run_surface_code_differential(7, p, 200, /*seed=*/700 + static_cast<uint64_t>(p * 1e6));
    }
}

TEST(TecoDiffSurfaceCode, D9) {
    const double error_rates[] = {1e-3, 3e-3, 1e-2};
    for (double p : error_rates) {
        SCOPED_TRACE("p=" + std::to_string(p));
        run_surface_code_differential(9, p, 200, /*seed=*/900 + static_cast<uint64_t>(p * 1e6));
    }
}

// ---------------------------------------------------------------------------
// TecoBatchSession: exercises the persistent-context TecoSession API.
// ---------------------------------------------------------------------------

#include <chrono>

TEST(TecoBatchSession, LineChainD3) {
    auto mwpm = make_line_chain_mwpm();
    auto session = pm::teco::TecoSession::commit(mwpm);

    std::vector<std::vector<uint64_t>> shots = {
        {}, {0, 2}, {0, 1}, {1, 2}, {}
    };
    for (size_t si = 0; si < shots.size(); si++) {
        SCOPED_TRACE("shot[" + std::to_string(si) + "]");
        auto teco_result = session.decode(shots[si]);
        ASSERT_EQ(teco_result.status, pm::teco::TecoStatus::SUCCESS)
            << "kernel: " << teco_result.message;

        pm::MatchingGraph cpu_graph(3, 2);
        cpu_graph.add_edge(0, 1, 2, {0}, {});
        cpu_graph.add_edge(1, 2, 2, {1}, {});
        pm::Mwpm cpu_mwpm(pm::GraphFlooder(std::move(cpu_graph)));
        std::vector<uint8_t> cpu_obs(2, 0);
        pm::total_weight_int cpu_weight = 0;
        pm::decode_detection_events(cpu_mwpm, shots[si], cpu_obs.data(), cpu_weight, false);

        ASSERT_EQ(teco_result.obs_crossed.size(), 2u);
        EXPECT_EQ(teco_result.obs_crossed[0], cpu_obs[0]);
        EXPECT_EQ(teco_result.obs_crossed[1], cpu_obs[1]);
        EXPECT_EQ(teco_result.weight, cpu_weight);
    }
}

TEST(TecoBatchSession, SurfaceD5MultipleShots) {
    auto data = generate_surface_code_shots(5, 1e-2, 50, /*seed=*/42);
    const pm::weight_int num_distinct_weights = 10000;
    auto mwpm = pm::detector_error_model_to_mwpm(data.dem, num_distinct_weights);
    size_t num_obs = mwpm.flooder.graph.num_observables;

    auto session = pm::teco::TecoSession::commit(mwpm);

    for (size_t si = 0; si < data.shots.size(); si++) {
        SCOPED_TRACE("shot[" + std::to_string(si) + "]");
        auto teco_result = session.decode(data.shots[si]);
        ASSERT_EQ(teco_result.status, pm::teco::TecoStatus::SUCCESS)
            << "kernel: " << teco_result.message;

        auto cpu_result = pm::decode_detection_events_for_up_to_64_observables(
            mwpm, data.shots[si], false);

        ASSERT_EQ(teco_result.obs_crossed.size(), num_obs);
        for (size_t i = 0; i < num_obs; i++) {
            uint8_t cpu_bit = (cpu_result.obs_mask >> i) & 1u;
            EXPECT_EQ(teco_result.obs_crossed[i], cpu_bit)
                << "obs mismatch at index " << i;
        }
        EXPECT_EQ(teco_result.weight, cpu_result.weight);
    }
}

TEST(TecoBatchSession, HighShotRate) {
    auto data = generate_surface_code_shots(7, 1e-2, 200, /*seed=*/77);
    const pm::weight_int num_distinct_weights = 10000;
    auto mwpm = pm::detector_error_model_to_mwpm(data.dem, num_distinct_weights);
    size_t num_obs = mwpm.flooder.graph.num_observables;

    auto session = pm::teco::TecoSession::commit(mwpm);

    auto t0 = std::chrono::steady_clock::now();
    for (size_t si = 0; si < data.shots.size(); si++) {
        auto teco_result = session.decode(data.shots[si]);
        ASSERT_EQ(teco_result.status, pm::teco::TecoStatus::SUCCESS)
            << "shot[" << si << "] kernel: " << teco_result.message;

        auto cpu_result = pm::decode_detection_events_for_up_to_64_observables(
            mwpm, data.shots[si], false);
        ASSERT_EQ(teco_result.obs_crossed.size(), num_obs);
        for (size_t i = 0; i < num_obs; i++) {
            uint8_t cpu_bit = (cpu_result.obs_mask >> i) & 1u;
            EXPECT_EQ(teco_result.obs_crossed[i], cpu_bit);
        }
        EXPECT_EQ(teco_result.weight, cpu_result.weight);
    }
    auto t1 = std::chrono::steady_clock::now();
    double wall_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double us_per_shot = (wall_ms * 1000.0) / static_cast<double>(data.shots.size());
    std::printf("[BATCH] d=7 shots=%zu wall_ms=%.1f us_per_shot=%.0f\n",
                data.shots.size(), wall_ms, us_per_shot);
}
