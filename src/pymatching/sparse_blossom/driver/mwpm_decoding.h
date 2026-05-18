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
#ifndef __TECOCC__
#include "stim.h"
#endif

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
    for (size_t i = 0; i < obs_crossed.size(); i++)
        obs_crossed[i] = 0;
    weight = 0;
}

PM_DEV void fill_bit_vector_from_obs_mask(pm::obs_int obs_mask, uint8_t* obs_begin_ptr, size_t num_observables);
PM_DEV obs_int bit_vector_to_obs_mask(const PM_VECTOR_OF(uint8_t, pm::caps::DETECTIONS_PER_SHOT)& bit_vector);

#ifndef __TECOCC__
Mwpm detector_error_model_to_mwpm(
    const stim::DetectorErrorModel& detector_error_model,
    pm::weight_int num_distinct_weights,
    bool ensure_search_flooder_included = false,
    bool enable_correlations = false);
#endif

PM_DEV MatchingResult decode_detection_events_for_up_to_64_observables(
    pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events, bool edge_correlations);

PM_DEV void decode_detection_events(
    pm::Mwpm& mwpm,
    const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events,
    uint8_t* obs_begin_ptr,
    pm::total_weight_int& weight,
    bool edge_correlations);

#ifndef __TECOCC__
void decode_detection_events_to_match_edges(pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events);

void decode_detection_events_to_edges(
    pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events, PM_VECTOR_OF(int64_t, pm::caps::DETECTIONS_PER_SHOT)& edges);

void decode_detection_events_to_edges_with_edge_correlations(
    pm::Mwpm& mwpm, const PM_VECTOR_OF(uint64_t, pm::caps::DETECTIONS_PER_SHOT)& detection_events, PM_VECTOR_OF(int64_t, pm::caps::DETECTIONS_PER_SHOT)& edges);
#endif

}  // namespace pm

#endif  // PYMATCHING2_MWPM_DECODING_H
