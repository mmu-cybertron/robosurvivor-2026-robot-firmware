#include <stdio.h>

#include "host_test.h"

int main(void) {
    test_plan_executor_selects_plan_mode_and_layout();
    test_plan_executor_resolves_targets_and_step_progression();
    test_route_lookup_and_nearest_black_zone();
    test_router_node_path_matches_expected_path();
    test_router_section_ids_match_expected_path();
    test_router_direct_section_id_lookup_matches_edge_ids();
    test_router_costs_and_live_bus_policy_helpers();
    test_fallback_transitions();
    test_match_state_applies_lock_and_resource_rules();
    test_dual_mode_flow_progresses_after_success();
    test_match_runner_reports_first_step_for_each_mode();
    test_match_runner_previews_next_step_when_success_is_deterministic();
    test_match_runner_node_route_is_available();
    test_match_runner_section_ids_are_available();
    test_match_runner_advances_and_stops_on_failure();
    test_match_runner_can_complete_full_plan_in_auto_loop();
    test_bus_live_uses_observed_knowledge_and_reveal_flow();
    test_debug_cli_parsing_and_formatting();

    puts("host firmware tests passed");
    return 0;
}
