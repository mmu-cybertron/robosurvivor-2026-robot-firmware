#include "app_plan_executor.h"
#include "app_route.h"
#include "host_test.h"

void test_route_lookup_and_nearest_black_zone(void) {
    const route_entry_t *entry = NULL;
    app_plan_action_t drop_lock = {
        .type = ACT_DROP_LOCK,
        .branch_id = BRANCH_GREEN,
    };
    node_id_t target = NODE_ID_T_COUNT;

    TEST_ASSERT(app_route_get(NODE_START, NODE_LOCK_RED, &entry));
    TEST_ASSERT(entry != NULL);
    TEST_ASSERT(entry->valid);
    TEST_ASSERT(entry->step_count > 0u);

    TEST_ASSERT(app_route_target_node_for_action(&drop_lock, NODE_LOCK_GREEN, &target));
    TEST_ASSERT_EQ(NODE_BLACK_ZONE_RIGHT, target);
}
