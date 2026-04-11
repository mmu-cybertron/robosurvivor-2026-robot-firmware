#include "app_match.h"
#include "app_router.h"
#include "generated_layouts.h"
#include "host_test.h"

static void inject_layout_truth_reveal(app_match_t *match) {
    const uint8_t branch_id = match->pending_pick_reveal.branch_id;
    const uint8_t slot_index = match->pending_pick_reveal.slot_index;
    const uint8_t color_id = g_layouts[match->config.layout_id].slots[branch_id][slot_index];

    TEST_ASSERT(app_match_apply_pick_reveal(match, branch_id, slot_index, color_id));
}

void test_match_runner_reports_first_step_for_each_mode(void) {
    app_match_t match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t omni = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_OMNISCIENT};
    app_match_config_t bus = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};
    app_match_config_t bus_live = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_LIVE};

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &omni));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, step.action.type);
    TEST_ASSERT_EQ(BRANCH_BLUE, step.action.branch_id);
    TEST_ASSERT_EQ(NODE_LOCK_BLUE, step.target_node);
    TEST_ASSERT(step.has_route);
    TEST_ASSERT(step.route.step_count > 0u);

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &bus));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, step.action.type);
    TEST_ASSERT_EQ(BRANCH_YELLOW, step.action.branch_id);
    TEST_ASSERT_EQ(NODE_LOCK_YELLOW, step.target_node);

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &bus_live));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, step.action.type);
    TEST_ASSERT_EQ(BRANCH_YELLOW, step.action.branch_id);
    TEST_ASSERT_EQ(NODE_LOCK_YELLOW, step.target_node);
}

void test_match_runner_previews_next_step_when_success_is_deterministic(void) {
    app_match_t match = {0};
    app_match_step_view_t current_step = {0};
    app_match_step_view_t next_step = {0};
    app_match_config_t omni = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_OMNISCIENT};
    app_match_config_t bus_live = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_LIVE};
    uint8_t next_slot_index = 255u;

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &omni));
    TEST_ASSERT(app_match_get_current_step(&match, &current_step));
    TEST_ASSERT(app_match_preview_next_step(&match, &next_step));
    TEST_ASSERT(app_match_preview_next_resource_slot(&match, &next_slot_index));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, current_step.action.type);
    TEST_ASSERT_EQ(BRANCH_BLUE, current_step.action.branch_id);
    TEST_ASSERT_EQ(ACT_PICK_LOCK, next_step.action.type);
    TEST_ASSERT(next_step.target_node != current_step.target_node);
    TEST_ASSERT_EQ(0u, next_slot_index);

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &bus_live));
    TEST_ASSERT(app_match_get_current_step(&match, &current_step));
    TEST_ASSERT(app_match_preview_next_step(&match, &next_step));
    TEST_ASSERT(app_match_preview_next_resource_slot(&match, &next_slot_index));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, next_step.action.type);
    TEST_ASSERT_EQ(0u, next_slot_index);

    while (app_match_get_current_step(&match, &current_step) &&
           current_step.action.type != ACT_PICK_RESOURCE) {
        TEST_ASSERT(app_match_apply_step_success(&match));
    }
    TEST_ASSERT_EQ(ACT_PICK_RESOURCE, current_step.action.type);
    TEST_ASSERT(!app_match_preview_next_step(&match, &next_step));
    TEST_ASSERT(!app_match_preview_next_resource_slot(&match, &next_slot_index));
}

void test_match_runner_step_preview_distances_are_available(void) {
    app_match_t match = {0};
    app_match_step_view_t current_step = {0};
    app_match_step_view_t next_step = {0};
    app_match_config_t bus = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};
    uint16_t distance_mm = 0u;
    uint16_t next_distance_mm = 0u;

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &bus));
    TEST_ASSERT(app_match_get_current_step(&match, &current_step));
    TEST_ASSERT_EQ(NODE_LOCK_YELLOW, current_step.target_node);
    TEST_ASSERT(app_router_distance_mm_get(match.state.current_node, current_step.target_node,
                                           &distance_mm));
    TEST_ASSERT_EQ(950u, distance_mm);

    TEST_ASSERT(app_match_preview_next_step(&match, &next_step));
    TEST_ASSERT_EQ(NODE_LOCK_BLUE, next_step.target_node);
    TEST_ASSERT(app_router_distance_mm_get(current_step.target_node, next_step.target_node,
                                           &next_distance_mm));
    TEST_ASSERT_EQ(600u, next_distance_mm);
}

void test_match_runner_step_preview_segment_breakdowns_are_available(void) {
    app_match_t match = {0};
    app_match_step_view_t current_step = {0};
    app_match_step_view_t next_step = {0};
    app_match_config_t bus = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};
    char buffer[256] = {0};
    char next_buffer[256] = {0};

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &bus));
    TEST_ASSERT(app_match_get_current_step(&match, &current_step));
    TEST_ASSERT(app_router_distance_segments_format(match.state.current_node,
                                                    current_step.target_node, buffer,
                                                    sizeof(buffer)));
    TEST_ASSERT_STR_EQ(
        "START -> C_START: 300 mm | C_START -> J_MAIN: 250 mm | J_MAIN -> J_YELLOW: 200 mm | "
        "J_YELLOW -> ENTRY_YELLOW: 180 mm | ENTRY_YELLOW -> LOCK_YELLOW: 20 mm",
        buffer);

    TEST_ASSERT(app_match_preview_next_step(&match, &next_step));
    TEST_ASSERT(app_router_distance_segments_format(current_step.target_node,
                                                    next_step.target_node, next_buffer,
                                                    sizeof(next_buffer)));
    TEST_ASSERT_STR_EQ("LOCK_YELLOW -> ENTRY_YELLOW: 20 mm | "
                       "ENTRY_YELLOW -> J_YELLOW: 180 mm | "
                       "J_YELLOW -> J_BLUE: 200 mm | "
                       "J_BLUE -> ENTRY_BLUE: 180 mm | "
                       "ENTRY_BLUE -> LOCK_BLUE: 20 mm",
                       next_buffer);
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
    app_match_t bus_live_match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t omni = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_OMNISCIENT};
    app_match_config_t bus = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_ROUTE};
    app_match_config_t bus_live = {.layout_id = 0u, .plan_mode = APP_PLAN_MODE_BUS_LIVE};
    unsigned omni_steps = 0u;
    unsigned bus_steps = 0u;
    unsigned bus_live_steps = 0u;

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

    app_match_init(&bus_live_match);
    TEST_ASSERT(app_match_start(&bus_live_match, &bus_live));
    while (app_match_get_current_step(&bus_live_match, &step)) {
        TEST_ASSERT(app_match_apply_step_success(&bus_live_match));
        if (app_match_has_pending_pick_reveal(&bus_live_match)) {
            inject_layout_truth_reveal(&bus_live_match);
        }
        bus_live_steps += 1u;
    }
    TEST_ASSERT_EQ(APP_MATCH_RUN_COMPLETED, bus_live_match.run_state);
    TEST_ASSERT(bus_live_match.state.completed);
    TEST_ASSERT(bus_live_steps > 0u);
}
