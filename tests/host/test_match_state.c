#include "app_match_state.h"
#include "app_plan_executor.h"
#include "app_route.h"
#include "host_test.h"

void test_match_state_applies_lock_and_resource_rules(void) {
    app_match_state_t state = {0};
    app_plan_action_t pick_lock = {
        .type = ACT_PICK_LOCK,
        .branch_id = BRANCH_RED,
    };
    app_plan_action_t drop_lock = {
        .type = ACT_DROP_LOCK,
        .branch_id = BRANCH_RED,
    };
    app_plan_action_t bad_slot_two = {
        .type = ACT_PICK_RESOURCE,
        .branch_id = BRANCH_RED,
        .slot_index = 1u,
    };
    app_plan_action_t drop_red = {
        .type = ACT_DROP_RESOURCE,
        .color_id = COLOR_RED,
    };

    TEST_ASSERT(app_match_state_init(&state, 0u));
    TEST_ASSERT_EQ(NODE_START, state.current_node);
    TEST_ASSERT_EQ(0, state.plan_step_index);

    TEST_ASSERT(app_match_state_apply_success(&state, &pick_lock, NODE_LOCK_RED));
    TEST_ASSERT_EQ(NODE_LOCK_RED, state.current_node);
    TEST_ASSERT_EQ(1u << BRANCH_RED, state.held_locks_mask);
    TEST_ASSERT_EQ(1, state.held_lock_count);
    TEST_ASSERT_EQ(1, state.plan_step_index);

    TEST_ASSERT(app_match_state_apply_success(&state, &drop_lock, NODE_BLACK_ZONE));
    TEST_ASSERT_EQ(0, state.held_locks_mask);
    TEST_ASSERT_EQ(0, state.held_lock_count);
    TEST_ASSERT_EQ(1u << BRANCH_RED, state.locks_cleared_mask);
    TEST_ASSERT_EQ(2, state.plan_step_index);

    TEST_ASSERT(!app_match_state_apply_success(&state, &bad_slot_two, NODE_R_RED_2));
    TEST_ASSERT_EQ(2, state.plan_step_index);

    TEST_ASSERT(!app_match_state_apply_success(&state, &drop_red, NODE_ZONE_RED));
    TEST_ASSERT_EQ(2, state.plan_step_index);
}

void test_dual_mode_flow_progresses_after_success(void) {
    app_match_state_t state = {0};
    app_plan_action_t action = {0};
    node_id_t target = NODE_ID_T_COUNT;

    TEST_ASSERT(app_match_state_init(&state, 0u));

    TEST_ASSERT(
        app_plan_executor_get_action(APP_PLAN_MODE_BUS_ROUTE, 0u, state.plan_step_index, &action));
    TEST_ASSERT_EQ(BRANCH_YELLOW, action.branch_id);
    TEST_ASSERT(app_route_target_node_for_action(&action, state.current_node, &target));
    TEST_ASSERT(app_match_state_apply_success(&state, &action, target));
    TEST_ASSERT_EQ(1, state.plan_step_index);
    TEST_ASSERT_EQ(NODE_LOCK_YELLOW, state.current_node);

    TEST_ASSERT(
        app_plan_executor_get_action(APP_PLAN_MODE_BUS_ROUTE, 0u, state.plan_step_index, &action));
    TEST_ASSERT_EQ(BRANCH_BLUE, action.branch_id);
}
