#include <math.h>

#include "app_bus_live_policy.h"
#include "app_match.h"
#include "app_plan_executor.h"
#include "app_route.h"
#include "app_router.h"
#include "generated_layouts.h"
#include "host_test.h"

static void assert_float_near(float expected, float actual, float tolerance) {
    TEST_ASSERT(fabsf(expected - actual) <= tolerance);
}

static void inject_layout_truth_reveal(app_match_t *match) {
    const uint8_t branch_id = match->pending_pick_reveal.branch_id;
    const uint8_t slot_index = match->pending_pick_reveal.slot_index;
    const uint8_t color_id = g_layouts[match->config.layout_id].slots[branch_id][slot_index];

    TEST_ASSERT(app_match_apply_pick_reveal(match, branch_id, slot_index, color_id));
}

void test_router_node_path_matches_expected_path(void) {
    char buffer[256] = {0};

    TEST_ASSERT(app_router_node_path_format(NODE_START, NODE_LOCK_RED, buffer, sizeof(buffer)));
    TEST_ASSERT_STR_EQ("START -> C_START -> J_MAIN -> ENTRY_RED -> LOCK_RED", buffer);
}

void test_router_section_ids_match_expected_path(void) {
    char buffer[256] = {0};

    TEST_ASSERT(app_router_section_ids_format(NODE_START, NODE_LOCK_RED, buffer, sizeof(buffer)));
    TEST_ASSERT_STR_EQ("0, 1, 25, 29", buffer);
}

void test_router_direct_section_id_lookup_matches_edge_ids(void) {
    uint16_t section_id = 999u;

    TEST_ASSERT(
        app_router_section_id_get(APP_ROUTER_NODE_START, APP_ROUTER_NODE_C_START, &section_id));
    TEST_ASSERT_EQ(0u, section_id);

    TEST_ASSERT(
        app_router_section_id_get(APP_ROUTER_NODE_C_START, APP_ROUTER_NODE_START, &section_id));
    TEST_ASSERT_EQ(0u, section_id);

    TEST_ASSERT(
        app_router_section_id_get(APP_ROUTER_NODE_J_MAIN, APP_ROUTER_NODE_ENTRY_RED, &section_id));
    TEST_ASSERT_EQ(25u, section_id);

    TEST_ASSERT(
        !app_router_section_id_get(APP_ROUTER_NODE_START, APP_ROUTER_NODE_J_MAIN, &section_id));
}

void test_router_costs_and_live_bus_policy_helpers(void) {
    float cost_s = 0.0f;
    node_id_t black_zone = NODE_ID_T_COUNT;
    app_match_t match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t config = {
        .layout_id = 0u,
        .plan_mode = APP_PLAN_MODE_BUS_LIVE,
    };

    TEST_ASSERT(app_router_cost_get(NODE_START, NODE_LOCK_RED, &cost_s));
    assert_float_near(4.24375f, cost_s, 0.0005f);

    TEST_ASSERT(app_router_nearest_black_zone(NODE_LOCK_GREEN, &black_zone));
    TEST_ASSERT_EQ(NODE_BLACK_ZONE, black_zone);

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &config));
    TEST_ASSERT(app_match_get_current_step(&match, &step));
    TEST_ASSERT_EQ(ACT_PICK_LOCK, step.action.type);
    TEST_ASSERT_EQ(BRANCH_YELLOW, step.action.branch_id);
}

void test_bus_live_uses_observed_knowledge_and_reveal_flow(void) {
    app_match_state_t layout_zero_state = {0};
    app_match_state_t layout_one_state = {0};
    app_bus_live_knowledge_t knowledge = {0};
    app_plan_action_t action_zero = {0};
    app_plan_action_t action_one = {0};
    app_match_t match = {0};
    app_match_step_view_t step = {0};
    app_match_config_t config = {
        .layout_id = 0u,
        .plan_mode = APP_PLAN_MODE_BUS_LIVE,
    };
    unsigned guard = 0u;

    TEST_ASSERT(app_match_state_init(&layout_zero_state, 0u));
    TEST_ASSERT(app_match_state_init(&layout_one_state, 1u));
    layout_zero_state.locks_cleared_mask = 0x0Fu;
    layout_one_state.locks_cleared_mask = 0x0Fu;
    app_bus_live_knowledge_init(&knowledge);

    TEST_ASSERT(app_plan_executor_get_action_for_state(APP_PLAN_MODE_BUS_LIVE, &layout_zero_state,
                                                       &knowledge, &action_zero));
    TEST_ASSERT(app_plan_executor_get_action_for_state(APP_PLAN_MODE_BUS_LIVE, &layout_one_state,
                                                       &knowledge, &action_one));
    TEST_ASSERT_EQ(ACT_PICK_RESOURCE, action_zero.type);
    TEST_ASSERT_EQ(action_zero.type, action_one.type);
    TEST_ASSERT_EQ(action_zero.branch_id, action_one.branch_id);
    TEST_ASSERT_EQ(action_zero.slot_index, action_one.slot_index);

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &config));

    while (!app_match_has_pending_pick_reveal(&match) && guard < 16u) {
        TEST_ASSERT(app_match_get_current_step(&match, &step));
        TEST_ASSERT(app_match_apply_step_success(&match));
        guard += 1u;
    }

    TEST_ASSERT(app_match_has_pending_pick_reveal(&match));
    TEST_ASSERT_EQ(0, match.state.inventory_count);
    TEST_ASSERT(!app_match_get_current_step(&match, &step));
    TEST_ASSERT(!app_match_apply_pick_reveal(&match, BRANCH_RED, 1u, COLOR_RED));

    {
        const uint8_t branch_id = match.pending_pick_reveal.branch_id;
        const uint8_t slot_index = match.pending_pick_reveal.slot_index;
        const uint8_t color_id = g_layouts[config.layout_id].slots[branch_id][slot_index];

        TEST_ASSERT_EQ(APP_POLICY_COLOR_UNKNOWN,
                       match.bus_live_knowledge.known_slots[branch_id][slot_index]);
        TEST_ASSERT(app_match_apply_pick_reveal(&match, branch_id, slot_index, color_id));
        TEST_ASSERT_EQ(1, match.state.inventory_count);
        TEST_ASSERT_EQ(color_id, match.state.inventory_items[0].color_id);
        TEST_ASSERT_EQ(1, match.state.carried_resource_counts[color_id]);
        TEST_ASSERT_EQ(color_id, match.bus_live_knowledge.known_slots[branch_id][slot_index]);
    }

    TEST_ASSERT(!app_match_has_pending_pick_reveal(&match));
    TEST_ASSERT(app_match_get_current_step(&match, &step));

    app_match_init(&match);
    TEST_ASSERT(app_match_start(&match, &config));
    while (app_match_get_current_step(&match, &step)) {
        TEST_ASSERT(app_match_apply_step_success(&match));
        if (app_match_has_pending_pick_reveal(&match)) {
            inject_layout_truth_reveal(&match);
        }
    }
    TEST_ASSERT_EQ(APP_MATCH_RUN_COMPLETED, match.run_state);
    TEST_ASSERT(match.state.completed);
    TEST_ASSERT_EQ(8, match.state.placed_resource_count);
}
