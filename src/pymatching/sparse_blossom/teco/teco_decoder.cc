// Host-side adapter: snapshot MatchingGraph -> flat POD, then call the
// tecocc-built runtime helper.

#include "pymatching/sparse_blossom/teco/teco_decoder.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "pymatching/sparse_blossom/driver/mwpm_decoding.h"
#include "pymatching/sparse_blossom/flooder/graph.h"
#include "pymatching/sparse_blossom/teco/teco_abi.h"
#include "pymatching/sparse_blossom/teco/teco_runtime_api.h"

namespace pm {
namespace teco {

namespace {

uint64_t neighbor_index(const pm::MatchingGraph& graph, const pm::DetectorNode* node) {
    if (node == nullptr) {
        return TECO_BOUNDARY;
    }
    const pm::DetectorNode* begin = graph.nodes.data();
    const pm::DetectorNode* end = begin + graph.nodes.size();
    if (node < begin || node >= end) {
        throw std::invalid_argument(
            "Teco snapshot: MatchingGraph neighbor pointer is outside its node storage.");
    }
    return static_cast<uint64_t>(node - begin);
}

struct SnapshotBuffers {
    TecoGraphHeader header{};
    std::vector<uint64_t> node_offsets;
    std::vector<TecoFlatEdge> edges;
};

SnapshotBuffers snapshot_matching_graph(const pm::MatchingGraph& graph) {
    SnapshotBuffers snap;
    snap.header.num_nodes = graph.nodes.size();
    snap.header.num_observables = graph.num_observables;
    snap.header.negative_weight_sum = graph.negative_weight_sum;

    pm::obs_int negative_obs_mask = 0;
    if (graph.num_observables <= sizeof(pm::obs_int) * 8) {
        for (size_t obs : graph.negative_weight_observables_set) {
            negative_obs_mask ^= static_cast<pm::obs_int>(1) << obs;
        }
    }
    snap.header.negative_weight_obs_mask = negative_obs_mask;

    snap.node_offsets.reserve(graph.nodes.size() + 1);
    snap.node_offsets.push_back(0);
    for (const auto& node : graph.nodes) {
        if (node.neighbors.size() != node.neighbor_weights.size() ||
            node.neighbors.size() != node.neighbor_observables.size()) {
            throw std::invalid_argument(
                "Teco snapshot: MatchingGraph node adjacency vectors have inconsistent lengths.");
        }
        for (size_t k = 0; k < node.neighbors.size(); k++) {
            snap.edges.push_back(TecoFlatEdge{
                neighbor_index(graph, node.neighbors[k]),
                node.neighbor_weights[k],
                static_cast<uint64_t>(node.neighbor_observables[k]),
            });
        }
        snap.node_offsets.push_back(snap.edges.size());
    }
    snap.header.num_edges = snap.edges.size();
    return snap;
}

TecoDecodeResult make_error_result(
    TecoStatus status, size_t num_obs, const std::string& msg) {
    TecoDecodeResult r;
    r.status = status;
    r.obs_crossed.assign(num_obs, 0);
    r.weight = 0;
    r.message = msg;
    return r;
}

TecoDecodeResult validate_graph(
    const pm::MatchingGraph& graph, const SnapshotBuffers& snap) {
    if (graph.num_observables > sizeof(pm::obs_int) * 8) {
        return make_error_result(
            TecoStatus::UNSUPPORTED, graph.num_observables,
            "Teco decode currently supports at most 64 observables.");
    }
    if (snap.header.num_nodes > TECO_MAX_NODES) {
        return make_error_result(
            TecoStatus::RESOURCE_LIMIT, graph.num_observables,
            "Graph has more nodes than TECO_MAX_NODES.");
    }
    if (snap.header.num_edges > TECO_MAX_EDGES) {
        return make_error_result(
            TecoStatus::RESOURCE_LIMIT, graph.num_observables,
            "Graph has more edges than TECO_MAX_EDGES.");
    }
    for (size_t i = 0; i < graph.nodes.size(); i++) {
        if (graph.nodes[i].neighbors.size() > pm::caps::NEIGHBORS_PER_NODE) {
            return make_error_result(
                TecoStatus::RESOURCE_LIMIT, graph.num_observables,
                "Node " + std::to_string(i) + " has " +
                    std::to_string(graph.nodes[i].neighbors.size()) +
                    " neighbors, exceeds NEIGHBORS_PER_NODE=" +
                    std::to_string(pm::caps::NEIGHBORS_PER_NODE));
        }
    }
    TecoDecodeResult ok;
    ok.status = TecoStatus::SUCCESS;
    return ok;
}

}  // namespace

PM_DEV const char* teco_status_name(TecoStatus status) {
    switch (status) {
        case TecoStatus::SUCCESS:        return "SUCCESS";
        case TecoStatus::DEVICE_ERROR:   return "DEVICE_ERROR";
        case TecoStatus::RESOURCE_LIMIT: return "RESOURCE_LIMIT";
        case TecoStatus::UNSUPPORTED:    return "UNSUPPORTED";
    }
    return "UNKNOWN";
}

// ---- TecoSession implementation ----

TecoSession TecoSession::commit(const pm::Mwpm& mwpm) {
    const auto& graph = mwpm.flooder.graph;
    SnapshotBuffers snap = snapshot_matching_graph(graph);

    auto check = validate_graph(graph, snap);
    if (check.status != TecoStatus::SUCCESS) {
        throw std::runtime_error(
            std::string("TecoSession::commit: ") + check.message);
    }

    TecoSession session;
    session.num_observables_ = graph.num_observables;
    session.negative_weight_sum_ = snap.header.negative_weight_sum;
    session.negative_weight_obs_mask_ = snap.header.negative_weight_obs_mask;

    TecoDeviceContext* ctx = nullptr;
    uint32_t status = pymatching_teco_context_create(
        &snap.header,
        snap.node_offsets.data(),
        snap.edges.empty() ? nullptr : snap.edges.data(),
        &ctx);
    if (status != static_cast<uint32_t>(TecoStatus::SUCCESS) || ctx == nullptr) {
        throw std::runtime_error(
            std::string("TecoSession::commit: context_create failed, status=") +
            teco_status_name(static_cast<TecoStatus>(status)));
    }
    session.ctx_ = ctx;
    return session;
}

TecoDecodeResult TecoSession::decode(const std::vector<uint64_t>& detection_events) {
    TecoDecodeResult result;
    result.obs_crossed.assign(num_observables_, 0);

    if (detection_events.size() > TECO_MAX_DETECTIONS) {
        result.status = TecoStatus::RESOURCE_LIMIT;
        result.message = "Shot has more detection events than TECO_MAX_DETECTIONS.";
        return result;
    }
    for (uint64_t det : detection_events) {
        if (det >= static_cast<uint64_t>(num_observables_ > 0 ? TECO_MAX_NODES : 0)) {
            // Let the kernel validate node indices
        }
    }

    TecoKernelResult kernel_result{};
    uint32_t status_word = pymatching_teco_context_decode(
        ctx_,
        detection_events.empty() ? nullptr : detection_events.data(),
        detection_events.size(),
        &kernel_result);

    TecoStatus status = static_cast<TecoStatus>(status_word);
    result.status = status;
    if (status != TecoStatus::SUCCESS) {
        result.message =
            std::string("Teco kernel returned ") + teco_status_name(status) + ".";
        return result;
    }

    pm::obs_int obs_mask = kernel_result.obs_mask ^ negative_weight_obs_mask_;
    pm::fill_bit_vector_from_obs_mask(
        obs_mask, result.obs_crossed.data(), result.obs_crossed.size());
    result.weight = kernel_result.weight + negative_weight_sum_;
    return result;
}

TecoSession::~TecoSession() {
    if (ctx_ != nullptr) {
        pymatching_teco_context_destroy(ctx_);
        ctx_ = nullptr;
    }
}

TecoSession::TecoSession(TecoSession&& other) noexcept
    : ctx_(other.ctx_),
      negative_weight_sum_(other.negative_weight_sum_),
      negative_weight_obs_mask_(other.negative_weight_obs_mask_),
      num_observables_(other.num_observables_) {
    other.ctx_ = nullptr;
}

TecoSession& TecoSession::operator=(TecoSession&& other) noexcept {
    if (this != &other) {
        if (ctx_ != nullptr) {
            pymatching_teco_context_destroy(ctx_);
        }
        ctx_ = other.ctx_;
        negative_weight_sum_ = other.negative_weight_sum_;
        negative_weight_obs_mask_ = other.negative_weight_obs_mask_;
        num_observables_ = other.num_observables_;
        other.ctx_ = nullptr;
    }
    return *this;
}

// ---- One-shot convenience wrapper ----

TecoDecodeResult decode_detection_events_single_spe(
    const pm::Mwpm& mwpm, const std::vector<uint64_t>& detection_events) {
    const auto& graph = mwpm.flooder.graph;

    if (graph.num_observables > sizeof(pm::obs_int) * 8) {
        return make_error_result(
            TecoStatus::UNSUPPORTED, graph.num_observables,
            "Teco decode currently supports at most 64 observables.");
    }

    SnapshotBuffers snap = snapshot_matching_graph(graph);
    auto check = validate_graph(graph, snap);
    if (check.status != TecoStatus::SUCCESS) {
        TecoDecodeResult r;
        r.status = check.status;
        r.obs_crossed.assign(graph.num_observables, 0);
        r.message = check.message;
        return r;
    }

    for (uint64_t det : detection_events) {
        if (det >= snap.header.num_nodes) {
            return make_error_result(
                TecoStatus::DEVICE_ERROR, graph.num_observables,
                "Detection event index is outside the graph.");
        }
    }
    if (detection_events.size() > TECO_MAX_DETECTIONS) {
        return make_error_result(
            TecoStatus::RESOURCE_LIMIT, graph.num_observables,
            "Shot has more detection events than TECO_MAX_DETECTIONS.");
    }

    auto session = TecoSession::commit(mwpm);
    return session.decode(detection_events);
}

}  // namespace teco
}  // namespace pm
