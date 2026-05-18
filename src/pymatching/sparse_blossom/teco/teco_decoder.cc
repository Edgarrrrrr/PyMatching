// Host-side adapter: snapshot MatchingGraph -> flat POD, then call the
// tecocc-built runtime helper.

#include "pymatching/sparse_blossom/teco/teco_decoder.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "pymatching/sparse_blossom/driver/mwpm_decoding.h"  // fill_bit_vector_from_obs_mask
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

TecoDecodeResult decode_detection_events_single_spe(
    const pm::Mwpm& mwpm, const std::vector<uint64_t>& detection_events) {
    TecoDecodeResult result;
    const auto& graph = mwpm.flooder.graph;
    result.obs_crossed.assign(graph.num_observables, 0);

    if (graph.num_observables > sizeof(pm::obs_int) * 8) {
        result.status = TecoStatus::UNSUPPORTED;
        result.message = "Teco decode currently supports at most 64 observables.";
        return result;
    }

    SnapshotBuffers snap = snapshot_matching_graph(graph);

    if (snap.header.num_nodes > TECO_MAX_NODES) {
        result.status = TecoStatus::RESOURCE_LIMIT;
        result.message = "Graph has more nodes than TECO_MAX_NODES.";
        return result;
    }
    if (snap.header.num_edges > TECO_MAX_EDGES) {
        result.status = TecoStatus::RESOURCE_LIMIT;
        result.message = "Graph has more edges than TECO_MAX_EDGES.";
        return result;
    }
    if (detection_events.size() > TECO_MAX_DETECTIONS) {
        result.status = TecoStatus::RESOURCE_LIMIT;
        result.message = "Shot has more detection events than TECO_MAX_DETECTIONS.";
        return result;
    }
    for (size_t i = 0; i < graph.nodes.size(); i++) {
        if (graph.nodes[i].neighbors.size() > pm::caps::NEIGHBORS_PER_NODE) {
            result.status = TecoStatus::RESOURCE_LIMIT;
            result.message = "Node " + std::to_string(i) + " has " +
                std::to_string(graph.nodes[i].neighbors.size()) +
                " neighbors, exceeds NEIGHBORS_PER_NODE=" +
                std::to_string(pm::caps::NEIGHBORS_PER_NODE);
            return result;
        }
    }
    for (uint64_t det : detection_events) {
        if (det >= snap.header.num_nodes) {
            result.status = TecoStatus::DEVICE_ERROR;
            result.message = "Detection event index is outside the graph.";
            return result;
        }
    }

    TecoKernelResult kernel_result{};
    uint32_t status_word = pymatching_teco_decode_host(
        &snap.header,
        snap.node_offsets.data(),
        snap.edges.empty() ? nullptr : snap.edges.data(),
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

    pm::obs_int obs_mask = kernel_result.obs_mask ^ snap.header.negative_weight_obs_mask;
    pm::fill_bit_vector_from_obs_mask(
        obs_mask, result.obs_crossed.data(), result.obs_crossed.size());
    result.weight = kernel_result.weight + snap.header.negative_weight_sum;
    return result;
}

}  // namespace teco
}  // namespace pm
