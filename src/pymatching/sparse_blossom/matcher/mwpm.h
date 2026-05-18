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

#ifndef PYMATCHING2_MWPM_H
#define PYMATCHING2_MWPM_H


#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#include "pymatching/sparse_blossom/flooder/graph_flooder.h"
#include "pymatching/sparse_blossom/matcher/alternating_tree.h"
#include "pymatching/sparse_blossom/search/search_flooder.h"

namespace pm {

class AltTreeNode;

struct MatchingResult {
    pm::obs_int obs_mask;
    total_weight_int weight;
    PM_DEV MatchingResult();

    PM_DEV bool operator==(const MatchingResult& rhs) const;

    PM_DEV bool operator!=(const MatchingResult& rhs) const;

    PM_DEV MatchingResult(obs_int obs_mask, total_weight_int weight);

    PM_DEV MatchingResult& operator+=(const MatchingResult& rhs);
    PM_DEV MatchingResult operator+(const MatchingResult& rhs) const;
};

struct Mwpm {
    GraphFlooder flooder;
    PM_ARENA(AltTreeNode, pm::caps::ALT_TREE_NODES_PER_MWPM) node_arena;
    SearchFlooder search_flooder;

    PM_DEV Mwpm();
    PM_DEV explicit Mwpm(GraphFlooder flooder);
#ifndef __TECOCC__
    Mwpm(GraphFlooder flooder, SearchFlooder search_flooder);
#endif
    PM_DEV Mwpm(Mwpm&& other) noexcept;
    PM_DEV Mwpm& operator=(Mwpm&& other) noexcept;

    PM_DEV AltTreeNode* make_child(
        AltTreeNode& parent,
        GraphFillRegion* child_inner_region,
        GraphFillRegion* child_outer_region,
        const CompressedEdge& child_inner_to_outer_edge,
        const CompressedEdge& child_compressed_edge);
    PM_DEV void process_event(const pm::MwpmEvent& event);
    PM_DEV void handle_blossom_shattering(const BlossomShatterEventData& event);
    PM_DEV void shatter_descendants_into_matches_and_freeze(AltTreeNode& alt_tree_node);
    PM_DEV void handle_tree_hitting_boundary(const RegionHitBoundaryEventData& event);
    PM_DEV void handle_region_hit_region(const MwpmEvent event);
    PM_DEV void handle_tree_hitting_match(
        GraphFillRegion* unmatched_region,
        GraphFillRegion* matched_region,
        const CompressedEdge& unmatched_to_matched_edge);
    PM_DEV void handle_tree_hitting_boundary_match(
        GraphFillRegion* unmatched_region,
        GraphFillRegion* matched_region,
        const CompressedEdge& unmatched_to_matched_edge);
    PM_DEV void handle_tree_hitting_self(const RegionHitRegionEventData& event, AltTreeNode* common_ancestor);
    PM_DEV void handle_tree_hitting_other_tree(const RegionHitRegionEventData& event);
    PM_DEV GraphFillRegion* pair_and_shatter_subblossoms_and_extract_matches(GraphFillRegion* region, MatchingResult& res);
    PM_DEV MatchingResult shatter_blossom_and_extract_matches(GraphFillRegion* region);

#ifndef __TECOCC__
    GraphFillRegion* pair_and_shatter_subblossoms_and_extract_match_edges(
        GraphFillRegion* region, PM_VECTOR_OF(CompressedEdge, pm::caps::MATCH_EDGES_PER_MWPM)& match_edges);
    void shatter_blossom_and_extract_match_edges(GraphFillRegion* region, PM_VECTOR_OF(CompressedEdge, pm::caps::MATCH_EDGES_PER_MWPM)& match_edges);
    void extract_paths_from_match_edges(
        const PM_VECTOR_OF(CompressedEdge, pm::caps::MATCH_EDGES_PER_MWPM)& match_edges, uint8_t* obs_begin_ptr, pm::total_weight_int& weight);
#endif

    PM_DEV void verify_invariants() const;

    PM_DEV void create_detection_event(DetectorNode* node);
    PM_DEV void reset();
};
}  // namespace pm

#endif  // PYMATCHING2_MWPM_H
