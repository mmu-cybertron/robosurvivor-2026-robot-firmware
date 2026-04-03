#include <stddef.h>

#include "app_route.h"

static const node_id_t k_branch_lock_nodes[BRANCH_ID_T_COUNT] = {
    NODE_LOCK_RED,
    NODE_LOCK_YELLOW,
    NODE_LOCK_BLUE,
    NODE_LOCK_GREEN,
};

static const node_id_t k_branch_slot_nodes[BRANCH_ID_T_COUNT][2] = {
    {NODE_R_RED_1, NODE_R_RED_2},
    {NODE_R_YELLOW_1, NODE_R_YELLOW_2},
    {NODE_R_BLUE_1, NODE_R_BLUE_2},
    {NODE_R_GREEN_1, NODE_R_GREEN_2},
};

static const node_id_t k_color_zone_nodes[COLOR_ID_T_COUNT] = {
    NODE_ZONE_RED,
    NODE_ZONE_YELLOW,
    NODE_ZONE_BLUE,
    NODE_ZONE_GREEN,
};

static node_id_t nearest_black_zone(node_id_t from_node) {
    const route_entry_t *left_entry = &g_route_table[from_node][NODE_BLACK_ZONE];
    const route_entry_t *right_entry = &g_route_table[from_node][NODE_BLACK_ZONE_RIGHT];

    if (!left_entry->valid) {
        return NODE_BLACK_ZONE_RIGHT;
    }
    if (!right_entry->valid) {
        return NODE_BLACK_ZONE;
    }
    if (left_entry->step_count <= right_entry->step_count) {
        return NODE_BLACK_ZONE;
    }
    return NODE_BLACK_ZONE_RIGHT;
}

bool app_route_get(node_id_t from_node, node_id_t to_node, const route_entry_t **entry) {
    if (entry == NULL || from_node >= NODE_ID_T_COUNT || to_node >= NODE_ID_T_COUNT) {
        return false;
    }

    const route_entry_t *candidate = &g_route_table[from_node][to_node];
    if (!candidate->valid || candidate->step_count == 0u) {
        return false;
    }

    *entry = candidate;
    return true;
}

bool app_route_target_node_for_action(const app_plan_action_t *action, node_id_t current_node,
                                      node_id_t *target_node) {
    if (action == NULL || target_node == NULL) {
        return false;
    }

    switch (action->type) {
    case ACT_PICK_LOCK:
        if (action->branch_id >= BRANCH_ID_T_COUNT) {
            return false;
        }
        *target_node = k_branch_lock_nodes[action->branch_id];
        return true;
    case ACT_DROP_LOCK:
        if (current_node >= NODE_ID_T_COUNT) {
            return false;
        }
        *target_node = nearest_black_zone(current_node);
        return true;
    case ACT_PICK_RESOURCE:
        if (action->branch_id >= BRANCH_ID_T_COUNT || action->slot_index > 1u) {
            return false;
        }
        *target_node = k_branch_slot_nodes[action->branch_id][action->slot_index];
        return true;
    case ACT_DROP_RESOURCE:
        if (action->color_id >= COLOR_ID_T_COUNT) {
            return false;
        }
        *target_node = k_color_zone_nodes[action->color_id];
        return true;
    case ACT_RETURN_START:
        *target_node = NODE_START;
        return true;
    case ACT_END_ROUND:
    default:
        return false;
    }
}
