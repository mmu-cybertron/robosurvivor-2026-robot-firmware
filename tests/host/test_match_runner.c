#include "app_match.h"
#include "host_test.h"

void test_match_runner_reports_first_step_for_each_mode(void) {
    app_match_t match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t omni = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_OMNISCIENT};
    app_match_config_t bus = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &omni));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, step.action.type);
    TEST_ASSERT_EQ(BRANCH_RED, step.action.branch_id);
    TEST_ASSERT_EQ(NODE_LOCK_RED, step.target_node);
    TEST_ASSERT(step.has_route);
    TEST_ASSERT(step.route.step_count > 0u);

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &bus));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, step.action.type);
    TEST_ASSERT_EQ(BRANCH_YELLOW, step.action.branch_id);
    TEST_ASSERT_EQ(NODE_LOCK_YELLOW, step.target_node);
}

void test_match_runner_advances_and_stops_on_failure(void) {
    app_match_t match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t cfg = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &cfg));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT(app_match_apply_step_success(&match));
    TEST_ASSERT_EQ(1, match.state.plan_step_index);
    TEST_ASSERT_EQ(NODE_LOCK_YELLOW, match.state.current_node);

    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(BRANCH_BLUE, step.action.branch_id);
    TEST_ASSERT(app_match_mark_failed(&match));
    TEST_ASSERT_EQ(APP_MATCH_RUN_FAILED, match.run_state);
    TEST_ASSERT(!app_match_get_current_step(&match, &step));
}

void test_match_runner_can_complete_full_plan_in_auto_loop(void) {
    app_match_t omni_match = {0};
    app_match_t bus_match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t omni = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_OMNISCIENT};
    app_match_config_t bus = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};
    unsigned omni_steps = 0u;
    unsigned bus_steps = 0u;

    app_match_init(&omni_match);
    TEST_ASSERT(app_match_start(&omni_match, &omni));
    while (app_match_get_current_step(&omni_match, &step)) {
        TEST_ASSERT(app_match_apply_step_success(&omni_match));
        omni_steps += 1u;
    }
    TEST_ASSERT_EQ(APP_MATCH_RUN_COMPLETED, omni_match.run_state);
    TEST_ASSERT(omni_match.state.completed);
    TEST_ASSERT(omni_steps > 0u);

    app_match_init(&bus_match);
    TEST_ASSERT(app_match_start(&bus_match, &bus));
    while (app_match_get_current_step(&bus_match, &step)) {
        TEST_ASSERT(app_match_apply_step_success(&bus_match));
        bus_steps += 1u;
    }
    TEST_ASSERT_EQ(APP_MATCH_RUN_COMPLETED, bus_match.run_state);
    TEST_ASSERT(bus_match.state.completed);
    TEST_ASSERT(bus_steps > 0u);
}
