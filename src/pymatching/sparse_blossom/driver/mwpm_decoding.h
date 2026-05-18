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

#ifndef PYMATCHING2_MWPM_DECODING_H
#define PYMATCHING2_MWPM_DECODING_H


#include "pymatching/sparse_blossom/teco/dev/pm_dev.h"
#include "pymatching/sparse_blossom/matcher/mwpm.h"
#include "stim.h"

namespace pm {

struct ExtendedMatchingResult {
    PM_DEV PM_VECTOR_OF(uint8_t, pm::caps::DETECTIONS_PER_SHOT) obs_crossed;
    total_weight_int weight;
    PM_DEV ExtendedMatchingResult();
    PM_DEV explicit ExtendedMatchingResult(size_t num_observables);

    PM_DEV bool operator==(const ExtendedMatchingResult& rhs) const;

    PM_DEV bool operator!=(const ExtendedMatchingResult& rhs) const;

    PM_DEV ExtendedMatchingResult(PM_VECTOR_OF(uint8_t, pm::caps::DETECTIONS_PER_SHOT) obs_crossed, total_weight_int weight);

    PM_DEV void reset();

    PM_DEV ExtendedMatchingResult& operator+=(const ExtendedMatchingResult& rhs);
    PM_DEV ExtendedMatchingResult operator+(const ExtendedMatchingResult& rhs) const;
};

PM_DEV inline void ExtendedMatchingResult::reset() {
    PM_DEV std::fill(obs_crossed.begin(), obs_crossed.end(), 0);
    weight = 0;
}

PM_DEV void fill_bit_vector_from_obs_mask(pm::obs_int obs_mask, uint8_t* obs_begin_ptr, size_t num_observables);
PM_DEV obs_int bit_vector_to_obs_mask(const PM_VECTOR_OF(uint8_t, pm::caps::DETECTIONS_PER_SHOT)& bit_vector);

Mwpm detector_error_model_to_mwpm(
    const stim::DetectorErrorModel& detector_error_model,
    pm::weight_int num_distinct_weights,
    bool ensure_search_flooder_included = false,
    bool enable_correlations = false);

MatchingResult decode_detection_events_for_up_to_64_observables(
    PM_DEV pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events, bool edge_correlations);

/// Used to decode detection events for an existing Mwpm object `mwpm', and a vector of
/// detection event indices `detection_events'. The predicted observables are XOR-ed into an
/// existing uint8_t array with at least `mwpm.flooder.graph.num_observables' elements,
/// the pointer to the first element of which is passed as the `obs_begin_ptr' argument.
/// The weight of the MWPM solution is added to the `weight' argument.
void decode_detection_events(
    pm::Mwpm& mwpm,
    const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events,
    uint8_t* obs_begin_ptr,
    pm::total_weight_int& weight,
    bool edge_correlations);

/// Decode detection events using a Mwpm object and vector of detection event indices
/// Returns the compressed edges in the matching: the pairs of detection events that are
/// matched to each other via paths.
PM_DEV void decode_detection_events_to_match_edges(pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events);

/// Decode detection events using a Mwpm object and vector of detection event indices.
/// Returns the edges in the matching: these are pairs of *detectors* forming *edges* in the
/// matching solution (rather than pairs of detection *events* matched via *paths* as returned
/// instead by `decode_detection_events_to_match_edges`).
void decode_detection_events_to_edges(
    PM_DEV pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events, PM_VECTOR_OF(int64_t, pm::caps::DETECTIONS_PER_SHOT)& edges);

void decode_detection_events_to_edges_with_edge_correlations(
    PM_DEV pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events, PM_VECTOR_OF(int64_t, pm::caps::DETECTIONS_PER_SHOT)& edges);

}  // namespace pm

#endif  // PYMATCHING2_MWPM_DECODING_H
