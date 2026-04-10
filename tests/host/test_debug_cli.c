#include "app_debug_cli.h"
#include "app_debug_format.h"
#include "host_test.h"

void test_debug_cli_parsing_and_formatting(void) {
    uint16_t layout_id = 999u;
    app_plan_mode_t mode = APP_PLAN_MODE_OMNISCIENT;
    app_debug_run_mode_t run_mode = APP_DEBUG_RUN_MODE_STEP;
    app_plan_action_t action = {
        .type = ACT_PICK_RESOURCE,
        .branch_id = BRANCH_GREEN,
        .slot_index = 1u,
    };
    app_match_state_t state = {0};
    char buffer[256] = {0};

    TEST_ASSERT(app_debug_cli_parse_layout_id("0", &layout_id));
    TEST_ASSERT_EQ(0, layout_id);
    TEST_ASSERT(!app_debug_cli_parse_layout_id("9999", &layout_id));

    TEST_ASSERT(app_debug_cli_parse_mode("omni", &mode));
    TEST_ASSERT_EQ(APP_PLAN_MODE_OMNISCIENT, mode);
    TEST_ASSERT(app_debug_cli_parse_mode("bus", &mode));
    TEST_ASSERT_EQ(APP_PLAN_MODE_BUS_ROUTE, mode);
    TEST_ASSERT(app_debug_cli_parse_mode("bus_live", &mode));
    TEST_ASSERT_EQ(APP_PLAN_MODE_BUS_LIVE, mode);
    TEST_ASSERT(!app_debug_cli_parse_mode("weird", &mode));

    TEST_ASSERT(app_debug_cli_parse_run_mode("", &run_mode));
    TEST_ASSERT_EQ(APP_DEBUG_RUN_MODE_STEP, run_mode);
    TEST_ASSERT(app_debug_cli_parse_run_mode("auto", &run_mode));
    TEST_ASSERT_EQ(APP_DEBUG_RUN_MODE_AUTO, run_mode);
    TEST_ASSERT(app_debug_cli_parse_run_mode("step", &run_mode));
    TEST_ASSERT_EQ(APP_DEBUG_RUN_MODE_STEP, run_mode);
    TEST_ASSERT(!app_debug_cli_parse_run_mode("retry", &run_mode));

    TEST_ASSERT(app_match_state_init(&state, 0u));
    TEST_ASSERT(app_debug_format_action(&action, buffer, sizeof(buffer)));
    TEST_ASSERT_STR_EQ("PICK_RESOURCE slot2", buffer);
    TEST_ASSERT(app_plan_executor_get_action(APP_PLAN_MODE_OMNISCIENT, 1u, 13u, &action));
    TEST_ASSERT_EQ(BRANCH_BLUE, action.branch_id);
    TEST_ASSERT_EQ(COLOR_GREEN, action.color_id);
    TEST_ASSERT_EQ(1u, action.slot_index);
    TEST_ASSERT(app_debug_format_pick_color(&action, buffer, sizeof(buffer)));
    TEST_ASSERT_STR_EQ("GREEN", buffer);

    TEST_ASSERT(app_debug_format_state(&state, buffer, sizeof(buffer)));
    TEST_ASSERT(strstr(buffer, "node=START") != NULL);
    TEST_ASSERT(strstr(buffer, "step=0") != NULL);

    TEST_ASSERT(
        app_debug_format_trace_line(3u, &action, NODE_R_GREEN_2, &state, buffer, sizeof(buffer)));
    TEST_ASSERT(strstr(buffer, "[step 03]") != NULL);
    TEST_ASSERT(strstr(buffer, "PICK_RESOURCE slot2") != NULL);
    TEST_ASSERT(strstr(buffer, "-> R_GREEN_2 |") != NULL);

    TEST_ASSERT(app_debug_format_final_summary(&state, buffer, sizeof(buffer)));
    TEST_ASSERT(strstr(buffer, "Final:") != NULL);
    TEST_ASSERT(strstr(buffer, "completed=no") != NULL);
}
