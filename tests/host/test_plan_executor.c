#include "app_plan_executor.h"
#include "app_route.h"
#include "host_test.h"

void test_plan_executor_selects_plan_mode_and_layout(void) {
    app_plan_action_t omni_action = {0};
    app_plan_action_t bus_action = {0};

    TEST_ASSERT(app_plan_executor_get_action(APP_PLAN_MODE_OMNISCIENT, 0u, 0u, &omni_action));
    TEST_ASSERT(app_plan_executor_get_action(APP_PLAN_MODE_BUS_ROUTE, 0u, 0u, &bus_action));

    TEST_ASSERT_EQ(ACT_PICK_LOCK, omni_action.type);
    TEST_ASSERT_EQ(BRANCH_BLUE, omni_action.branch_id);
    TEST_ASSERT_EQ(ACT_PICK_LOCK, bus_action.type);
    TEST_ASSERT_EQ(BRANCH_YELLOW, bus_action.branch_id);
    TEST_ASSERT(!app_plan_executor_get_action(APP_PLAN_MODE_BUS_LIVE, 0u, 0u, &bus_action));
}

void test_plan_executor_resolves_targets_and_step_progression(void) {
    app_plan_action_t first_action = {0};
    app_plan_action_t second_action = {0};
    node_id_t first_target = NODE_ID_T_COUNT;
    node_id_t second_target = NODE_ID_T_COUNT;

    TEST_ASSERT(app_plan_executor_get_action(APP_PLAN_MODE_OMNISCIENT, 0u, 0u, &first_action));
    TEST_ASSERT(app_plan_executor_get_action(APP_PLAN_MODE_OMNISCIENT, 0u, 1u, &second_action));

    TEST_ASSERT(app_route_target_node_for_action(&first_action, NODE_START, &first_target));
    TEST_ASSERT(app_route_target_node_for_action(&second_action, first_target, &second_target));

    TEST_ASSERT_EQ(NODE_LOCK_BLUE, first_target);
    TEST_ASSERT_EQ(NODE_LOCK_GREEN, second_target);
}
