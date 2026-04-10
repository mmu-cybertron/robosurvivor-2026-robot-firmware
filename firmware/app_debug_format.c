#include <stdio.h>
#include <string.h>

#include "app_debug_format.h"

static const char *k_node_names[NODE_ID_T_COUNT] = {
    "START",      "BLACK_ZONE", "BLACK_ZONE_RIGHT", "ZONE_RED",    "ZONE_YELLOW",
    "ZONE_BLUE",  "ZONE_GREEN", "LOCK_RED",         "LOCK_YELLOW", "LOCK_BLUE",
    "LOCK_GREEN", "R_RED_1",    "R_RED_2",          "R_YELLOW_1",  "R_YELLOW_2",
    "R_BLUE_1",   "R_BLUE_2",   "R_GREEN_1",        "R_GREEN_2",
};

static const char *k_route_step_names[ROUTE_STEP_T_COUNT] = {
    "STRAIGHT", "LEFT", "RIGHT", "ENTER_BRANCH", "STOP_ON_MARKER",
};

static const char *k_branch_names[BRANCH_ID_T_COUNT] = {
    "RED",
    "YELLOW",
    "BLUE",
    "GREEN",
};

static const char *k_color_names[COLOR_ID_T_COUNT] = {
    "RED",
    "YELLOW",
    "BLUE",
    "GREEN",
};

static const char *format_known_color_name(app_policy_known_color_t color) {
    if (color == APP_POLICY_COLOR_UNKNOWN) {
        return "?";
    }
    if ((uint8_t)color >= COLOR_ID_T_COUNT) {
        return "X";
    }
    return k_color_names[color];
}

const char *app_debug_format_branch_name(branch_id_t branch_id) {
    if (branch_id >= BRANCH_ID_T_COUNT) {
        return "UNKNOWN_BRANCH";
    }
    return k_branch_names[branch_id];
}

const char *app_debug_format_mode_name(app_plan_mode_t mode) {
    switch (mode) {
    case APP_PLAN_MODE_OMNISCIENT:
        return "omni";
    case APP_PLAN_MODE_BUS_ROUTE:
        return "bus";
    case APP_PLAN_MODE_BUS_LIVE:
        return "bus_live";
    default:
        return "unknown";
    }
}

const char *app_debug_format_node_name(node_id_t node_id) {
    if (node_id >= NODE_ID_T_COUNT) {
        return "UNKNOWN_NODE";
    }
    return k_node_names[node_id];
}

const char *app_debug_format_route_step_name(route_step_t route_step) {
    if (route_step >= ROUTE_STEP_T_COUNT) {
        return "UNKNOWN_STEP";
    }
    return k_route_step_names[route_step];
}

bool app_debug_format_action(const app_plan_action_t *action, char *buffer, size_t buffer_size) {
    if (action == NULL || buffer == NULL || buffer_size == 0u) {
        return false;
    }

    switch (action->type) {
    case ACT_PICK_LOCK:
        return snprintf(buffer, buffer_size, "PICK_LOCK %s",
                        app_debug_format_branch_name(action->branch_id)) > 0;
    case ACT_DROP_LOCK:
        return snprintf(buffer, buffer_size, "DROP_LOCK %s",
                        app_debug_format_branch_name(action->branch_id)) > 0;
    case ACT_PICK_RESOURCE:
        return snprintf(buffer, buffer_size, "PICK_RESOURCE slot%u",
                        (unsigned)(action->slot_index + 1u)) > 0;
    case ACT_DROP_RESOURCE:
        return snprintf(buffer, buffer_size, "DROP_RESOURCE %s", k_color_names[action->color_id]) >
               0;
    case ACT_RETURN_START:
        return snprintf(buffer, buffer_size, "RETURN_START") > 0;
    case ACT_END_ROUND:
        return snprintf(buffer, buffer_size, "END_ROUND") > 0;
    default:
        return snprintf(buffer, buffer_size, "UNKNOWN_ACTION") > 0;
    }
}

bool app_debug_format_pick_color(const app_plan_action_t *action, char *buffer,
                                 size_t buffer_size) {
    if (action == NULL || buffer == NULL || buffer_size == 0u ||
        action->type != ACT_PICK_RESOURCE ||
        action->color_id >= COLOR_ID_T_COUNT) {
        return false;
    }

    return snprintf(buffer, buffer_size, "%s", k_color_names[action->color_id]) > 0;
}

bool app_debug_format_route_steps(const route_entry_t *route, char *buffer, size_t buffer_size) {
    size_t used = 0u;

    if (route == NULL || buffer == NULL || buffer_size == 0u) {
        return false;
    }

    buffer[0] = '\0';
    for (uint8_t i = 0u; i < route->step_count; ++i) {
        const char *step_name = app_debug_format_route_step_name((route_step_t)route->steps[i]);
        int written =
            snprintf(buffer + used, buffer_size - used, "%s%s", i == 0u ? "" : " -> ", step_name);
        if (written < 0 || (size_t)written >= buffer_size - used) {
            return false;
        }
        used += (size_t)written;
    }

    return true;
}

bool app_debug_format_state(const app_match_state_t *state, char *buffer, size_t buffer_size) {
    if (state == NULL || buffer == NULL || buffer_size == 0u) {
        return false;
    }

    return snprintf(buffer, buffer_size,
                    "node=%s step=%u cleared=0x%02X held=0x%02X picked=0x%02X carried=[R:%u Y:%u "
                    "B:%u G:%u] placed=%u completed=%s",
                    app_debug_format_node_name(state->current_node),
                    (unsigned)state->plan_step_index, (unsigned)state->locks_cleared_mask,
                    (unsigned)state->held_locks_mask, (unsigned)state->picked_slots_mask,
                    (unsigned)state->carried_resource_counts[COLOR_RED],
                    (unsigned)state->carried_resource_counts[COLOR_YELLOW],
                    (unsigned)state->carried_resource_counts[COLOR_BLUE],
                    (unsigned)state->carried_resource_counts[COLOR_GREEN],
                    (unsigned)state->placed_resource_count, state->completed ? "yes" : "no") > 0;
}

bool app_debug_format_known_slots(const app_bus_live_knowledge_t *knowledge, char *buffer,
                                  size_t buffer_size) {
    if (knowledge == NULL || buffer == NULL || buffer_size == 0u) {
        return false;
    }

    return snprintf(buffer, buffer_size,
                    "observed=RED:%s,%s | YELLOW:%s,%s | BLUE:%s,%s | GREEN:%s,%s",
                    format_known_color_name(knowledge->known_slots[BRANCH_RED][0]),
                    format_known_color_name(knowledge->known_slots[BRANCH_RED][1]),
                    format_known_color_name(knowledge->known_slots[BRANCH_YELLOW][0]),
                    format_known_color_name(knowledge->known_slots[BRANCH_YELLOW][1]),
                    format_known_color_name(knowledge->known_slots[BRANCH_BLUE][0]),
                    format_known_color_name(knowledge->known_slots[BRANCH_BLUE][1]),
                    format_known_color_name(knowledge->known_slots[BRANCH_GREEN][0]),
                    format_known_color_name(knowledge->known_slots[BRANCH_GREEN][1])) > 0;
}

bool app_debug_format_trace_line(uint8_t step_index, const app_plan_action_t *action,
                                 node_id_t target_node, const app_match_state_t *state,
                                 char *buffer, size_t buffer_size) {
    char action_buffer[128] = {0};
    char state_buffer[256] = {0};

    if (buffer == NULL || buffer_size == 0u ||
        !app_debug_format_action(action, action_buffer, sizeof(action_buffer)) ||
        !app_debug_format_state(state, state_buffer, sizeof(state_buffer))) {
        return false;
    }

    return snprintf(buffer, buffer_size, "[step %02u] %s -> %s | %s", (unsigned)step_index,
                    action_buffer, app_debug_format_node_name(target_node), state_buffer) > 0;
}

bool app_debug_format_final_summary(const app_match_state_t *state, char *buffer,
                                    size_t buffer_size) {
    char state_buffer[256] = {0};

    if (buffer == NULL || buffer_size == 0u ||
        !app_debug_format_state(state, state_buffer, sizeof(state_buffer))) {
        return false;
    }

    return snprintf(buffer, buffer_size, "Final: %s", state_buffer) > 0;
}
