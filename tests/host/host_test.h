#ifndef HOST_TEST_H
#define HOST_TEST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_ASSERT(expr)                                                                          \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            fprintf(stderr, "%s:%d: assertion failed: %s\n", __FILE__, __LINE__, #expr);           \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

#define TEST_ASSERT_EQ(expected, actual)                                                           \
    do {                                                                                           \
        long long _expected = (long long)(expected);                                               \
        long long _actual = (long long)(actual);                                                   \
        if (_expected != _actual) {                                                                \
            fprintf(stderr, "%s:%d: expected %lld, got %lld\n", __FILE__, __LINE__, _expected,     \
                    _actual);                                                                      \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

#define TEST_ASSERT_STR_EQ(expected, actual)                                                       \
    do {                                                                                           \
        const char *_expected = (expected);                                                        \
        const char *_actual = (actual);                                                            \
        if (strcmp(_expected, _actual) != 0) {                                                     \
            fprintf(stderr, "%s:%d: expected \"%s\", got \"%s\"\n", __FILE__, __LINE__, _expected, \
                    _actual);                                                                      \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

void test_plan_executor_selects_plan_mode_and_layout(void);
void test_plan_executor_resolves_targets_and_step_progression(void);
void test_route_lookup_and_nearest_black_zone(void);
void test_router_node_path_matches_expected_path(void);
void test_router_section_ids_match_expected_path(void);
void test_router_direct_section_id_lookup_matches_edge_ids(void);
void test_router_costs_and_live_bus_policy_helpers(void);
void test_fallback_transitions(void);
void test_match_state_applies_lock_and_resource_rules(void);
void test_dual_mode_flow_progresses_after_success(void);
void test_match_runner_reports_first_step_for_each_mode(void);
void test_match_runner_previews_next_step_when_success_is_deterministic(void);
void test_match_runner_node_route_is_available(void);
void test_match_runner_section_ids_are_available(void);
void test_match_runner_advances_and_stops_on_failure(void);
void test_match_runner_can_complete_full_plan_in_auto_loop(void);
void test_bus_live_uses_observed_knowledge_and_reveal_flow(void);
void test_debug_cli_parsing_and_formatting(void);

#endif
