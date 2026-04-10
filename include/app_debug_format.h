#ifndef APP_DEBUG_FORMAT_H
#define APP_DEBUG_FORMAT_H

#include <stdbool.h>
#include <stddef.h>

#include "app_match_state.h"
#include "app_plan_executor.h"
#include "app_bus_live_policy.h"
#include "generated_routes.h"

const char *app_debug_format_mode_name(app_plan_mode_t mode);
const char *app_debug_format_node_name(node_id_t node_id);
const char *app_debug_format_route_step_name(route_step_t route_step);
const char *app_debug_format_branch_name(branch_id_t branch_id);
bool app_debug_format_action(const app_plan_action_t *action, char *buffer, size_t buffer_size);
bool app_debug_format_pick_color(const app_plan_action_t *action, char *buffer, size_t buffer_size);
bool app_debug_format_state(const app_match_state_t *state, char *buffer, size_t buffer_size);
bool app_debug_format_known_slots(const app_bus_live_knowledge_t *knowledge, char *buffer,
                                  size_t buffer_size);
bool app_debug_format_route_steps(const route_entry_t *route, char *buffer, size_t buffer_size);
bool app_debug_format_trace_line(uint8_t step_index, const app_plan_action_t *action,
                                 node_id_t target_node, const app_match_state_t *state,
                                 char *buffer, size_t buffer_size);
bool app_debug_format_final_summary(const app_match_state_t *state, char *buffer,
                                    size_t buffer_size);

#endif
