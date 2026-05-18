// Stage 1 smoke test: the host adapter can snapshot a tiny graph, launch
// the device kernel, get a SUCCESS for an empty syndrome and an UNSUPPORTED
// for any non-empty one. Later stages replace the UNSUPPORTED expectation
// with real differential checks against the CPU decoder.

#include "pymatching/sparse_blossom/teco/teco_decoder.h"

#include <array>
#include <cstdio>
#include <string>
#include <sys/wait.h>
#include <vector>

#include <gtest/gtest.h>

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
