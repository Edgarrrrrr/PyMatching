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

#ifndef PYMATCHING2_SEARCH_GRAPH_H
#define PYMATCHING2_SEARCH_GRAPH_H


#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#include <unordered_map>

#include "pymatching/sparse_blossom/flooder/graph.h"
#include "pymatching/sparse_blossom/search/search_detector_node.h"

namespace pm {

/// The edge on which two search regions collided
struct SearchGraphEdge {
    SearchDetectorNode* detector_node;
    size_t neighbor_index;
};

class SearchGraph {
   public:
    PM_DEV PM_VECTOR_OF(SearchDetectorNode, pm::caps::SEARCH_NODES_PER_GRAPH) nodes;
    size_t num_nodes;
    using NodeIndexPair = std::pair<size_t, size_t>;
    PM_DEV PM_VECTOR_OF(NodeIndexPair, pm::caps::SEARCH_NODES_PER_GRAPH) negative_weight_edges;

    // Used to restore weights after reweighting.
    PM_DEV PM_VECTOR_OF(PreviousWeight, pm::caps::SEARCH_NODES_PER_GRAPH) previous_weights;
    PM_DEV PM_MAP_OF(size_t, std::vector<std::vector<ImpliedWeightUnconverted>>, pm::caps::DEFAULT_MAP) edges_to_implied_weights_unconverted;

    PM_DEV SearchGraph();
    PM_DEV explicit SearchGraph(size_t num_nodes);
    PM_DEV SearchGraph(SearchGraph&& graph) noexcept;
    void add_edge(
        size_t u,
        size_t v,
        signed_weight_int weight,
        const PM_VECTOR_OF(size_t, pm::caps::SEARCH_NODES_PER_GRAPH)& observables,
        PM_DEV const PM_VECTOR_OF(ImpliedWeightUnconverted, pm::caps::SEARCH_NODES_PER_GRAPH)& implied_weights = {});
    void add_boundary_edge(
        size_t u,
        signed_weight_int weight,
        const PM_VECTOR_OF(size_t, pm::caps::SEARCH_NODES_PER_GRAPH)& observables,
        PM_DEV const PM_VECTOR_OF(ImpliedWeightUnconverted, pm::caps::SEARCH_NODES_PER_GRAPH)& implied_weights = {});
    PM_DEV void convert_implied_weights(const double normalizing_constant);
    PM_DEV void reweight(PM_VECTOR_OF(ImpliedWeight, pm::caps::SEARCH_NODES_PER_GRAPH)& implied_weights);
    PM_DEV void reweight_for_edge(const int64_t& u, const int64_t& v);
    PM_DEV void reweight_for_edges(const PM_VECTOR_OF(int64_t, pm::caps::SEARCH_NODES_PER_GRAPH)& edges);
    PM_DEV void undo_reweights();
};

PM_DEV inline void SearchGraph::reweight(PM_VECTOR_OF(ImpliedWeight, pm::caps::SEARCH_NODES_PER_GRAPH)& implied_weights) {
    apply_reweights(implied_weights, previous_weights);
}

}  // namespace pm

#endif  // PYMATCHING2_SEARCH_GRAPH_H
