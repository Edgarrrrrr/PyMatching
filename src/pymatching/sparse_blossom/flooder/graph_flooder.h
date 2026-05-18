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

#ifndef PYMATCHING2_GRAPH_FLOODER_H
#define PYMATCHING2_GRAPH_FLOODER_H


#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#ifndef __TECOCC__
#include <queue>
#endif

#include "pymatching/sparse_blossom/arena.h"
#include "pymatching/sparse_blossom/flooder/graph.h"
#include "pymatching/sparse_blossom/flooder/graph_fill_region.h"
#include "pymatching/sparse_blossom/flooder_matcher_interop/mwpm_event.h"
#include "pymatching/sparse_blossom/flooder_matcher_interop/region_edge.h"
#include "pymatching/sparse_blossom/tracker/flood_check_event.h"
#include "pymatching/sparse_blossom/tracker/radix_heap_queue.h"

namespace pm {

struct GraphFlooder {
    /// The graph of detector nodes that is being flooded.
    MatchingGraph graph;
    /// Tracks the next thing that will occur as flooding proceeds.
    /// The events are "tentative" because processing an event may remove another,
    /// for example if a region stops growing due to colliding with another region
    /// then the growing region will no longer reach other nodes even if those
    /// events were scheduled in this queue before the region collision was processed.
    ///
    /// Events are ordered by time; by when they will occur in a timeline.
    radix_heap_queue<false> queue;

    PM_ARENA(GraphFillRegion, pm::caps::REGIONS_PER_MWPM) region_arena;

    PM_DEV PM_VECTOR_OF(CompressedEdge, pm::caps::MATCH_EDGES_PER_MWPM) match_edges;

    /// These are the detection events that would occur if an error occurred on every edge that has a negative weight.
    /// Stored as a sorted vector of indices of detection events.
    PM_DEV PM_VECTOR_OF(uint64_t, pm::caps::MATCH_EDGES_PER_MWPM) negative_weight_detection_events;
    /// These are the observables that would be flipped if an error occurred on every edge that has a negative weight.
    /// Stored as a sorted vector of indices of observables.
    PM_DEV PM_VECTOR_OF(size_t, pm::caps::MATCH_EDGES_PER_MWPM) negative_weight_observables;
    /// Observable mask corresponding to the observables that would be flipped if an error occurred on every edge that
    /// has a negative weight. Only used for fewer than 64 (=sizeof(pm::obs_int)*8) observables.
    pm::obs_int negative_weight_obs_mask;
    /// The sum of the edge weights of all edges with negative edge weights.
    pm::total_weight_int negative_weight_sum;

    PM_DEV GraphFlooder();
    PM_DEV explicit GraphFlooder(MatchingGraph graph);
    PM_DEV GraphFlooder(GraphFlooder&&) noexcept;
    PM_DEV MwpmEvent run_until_next_mwpm_notification();
    PM_DEV void set_region_growing(pm::GraphFillRegion& region);
    PM_DEV void set_region_frozen(pm::GraphFillRegion& region);
    PM_DEV void set_region_shrinking(pm::GraphFillRegion& region);
    PM_DEV GraphFillRegion* create_blossom(PM_VECTOR_OF(RegionEdge, pm::caps::SHELL_NODES_PER_REGION)& contained_regions);
    PM_DEV void schedule_tentative_shrink_event(GraphFillRegion& region);
    PM_DEV void reschedule_events_at_detector_node(DetectorNode& detector_node);
    PM_DEV void do_region_created_at_empty_detector_node(GraphFillRegion& region, DetectorNode& detector_node);
    PM_DEV void do_region_arriving_at_empty_detector_node(
        GraphFillRegion& region, DetectorNode& empty_node, const DetectorNode& from_node, size_t from_to_empty_index);
    PM_DEV MwpmEvent do_region_shrinking(GraphFillRegion& shrinking_region);
    PM_DEV pm::MwpmEvent do_neighbor_interaction(DetectorNode& src, size_t src_to_dst_index, DetectorNode& dst);
    PM_DEV pm::MwpmEvent do_region_hit_boundary_interaction(DetectorNode& node);
    PM_DEV static MwpmEvent do_degenerate_implosion(const GraphFillRegion& region);
    PM_DEV static MwpmEvent do_blossom_shattering(GraphFillRegion& region);
    PM_DEV bool dequeue_decision(pm::FloodCheckEvent ev);
    PM_DEV std::pair<size_t, pm::cumulative_time_int> find_next_event_at_node_returning_neighbor_index_and_time(
        const DetectorNode& detector_node) const;
    PM_DEV pm::MwpmEvent do_look_at_node_event(DetectorNode& node);

    PM_DEV pm::FloodCheckEvent dequeue_valid();
    PM_DEV pm::MwpmEvent process_tentative_event_returning_mwpm_event(FloodCheckEvent tentative_event);

    PM_DEV void sync_negative_weight_observables_and_detection_events();
};

}  // namespace pm

#endif  // PYMATCHING2_GRAPH_FLOODER_H
