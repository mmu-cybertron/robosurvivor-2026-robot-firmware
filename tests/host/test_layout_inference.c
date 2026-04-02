#include "app_layout_inference.h"
#include "host_test.h"

void
test_layout_candidate_filtering(void)
{
    const app_layout_candidate_t candidates[] = {
        {.layout_id = 1u, .required_markers_mask = 0x01u, .requires_clear_zone = true},
        {.layout_id = 2u, .required_markers_mask = 0x03u, .requires_clear_zone = false},
        {.layout_id = 3u, .required_markers_mask = 0x00u, .requires_clear_zone = true},
        {.layout_id = 4u, .required_markers_mask = 0x04u, .requires_clear_zone = true},
    };
    const app_layout_observation_t observation = {
        .clear_zone = true,
        .markers_mask = 0x03u,
    };
    app_layout_candidate_t filtered[4] = {0};

    const size_t count = app_layout_filter_candidates(candidates, 4u, &observation,
                                                      filtered, 4u);

    TEST_ASSERT_EQ(3, count);
    TEST_ASSERT_EQ(1, filtered[0].layout_id);
    TEST_ASSERT_EQ(2, filtered[1].layout_id);
    TEST_ASSERT_EQ(3, filtered[2].layout_id);
}
