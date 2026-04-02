#include "app_layout_inference.h"

size_t app_layout_filter_candidates(const app_layout_candidate_t *input,
                                    size_t input_count,
                                    const app_layout_observation_t *observation,
                                    app_layout_candidate_t *output,
                                    size_t output_capacity) {
    size_t written = 0;

    if (input == NULL || observation == NULL || output == NULL) {
        return 0;
    }

    for (size_t i = 0; i < input_count && written < output_capacity; ++i) {
        const app_layout_candidate_t candidate = input[i];
        const bool markers_match =
            (candidate.required_markers_mask & ~observation->markers_mask) == 0u;
        const bool zone_match =
            !candidate.requires_clear_zone || observation->clear_zone;

        if (markers_match && zone_match) {
            output[written++] = candidate;
        }
    }

    return written;
}
