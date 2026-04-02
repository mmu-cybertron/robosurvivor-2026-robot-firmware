#ifndef APP_LAYOUT_INFERENCE_H
#define APP_LAYOUT_INFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t layout_id;
    uint8_t required_markers_mask;
    bool requires_clear_zone;
} app_layout_candidate_t;

typedef struct {
    bool clear_zone;
    uint8_t markers_mask;
} app_layout_observation_t;

size_t app_layout_filter_candidates(const app_layout_candidate_t *input,
                                    size_t input_count,
                                    const app_layout_observation_t *observation,
                                    app_layout_candidate_t *output,
                                    size_t output_capacity);

#endif
