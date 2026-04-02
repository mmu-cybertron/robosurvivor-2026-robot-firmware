#include "app_route.h"
#include "host_test.h"

void test_route_wrapper_validation(void) {
    const app_route_wrapper_t valid = {
        .present = true,
        .route =
            {
                .segment_count = 2u,
                .segment_ids = {3u, 7u},
            },
    };
    const app_route_wrapper_t invalid = {
        .present = false,
        .route =
            {
                .segment_count = 2u,
                .segment_ids = {3u, 7u},
            },
    };

    TEST_ASSERT(app_route_wrapper_validate(&valid));
    TEST_ASSERT(!app_route_wrapper_validate(&invalid));
}
