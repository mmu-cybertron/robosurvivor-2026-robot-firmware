#include <stddef.h>
#include <string.h>

#include "app_match_state.h"
#include "app_router.h"

#define APP_MATCH_STATE_PICKUP_S 1.2f
#define APP_MATCH_STATE_DROP_S 1.0f

/* Carry capacity counts both black locks and colored resources. */
static uint8_t total_carried_items(const app_match_state_t *state) {
    return (uint8_t)(state->inventory_count + state->held_lock_count);
}

static uint8_t slot_bit_index(uint8_t branch_id, uint8_t slot_index) {
    return (uint8_t)(branch_id * 2u + slot_index);
}

static bool advance_to_target(app_match_state_t *state, node_id_t target_node) {
    float route_cost_s = 0.0f;

    if (state == NULL || target_node >= NODE_ID_T_COUNT) {
        return false;
    }

    if (!app_router_cost_get(state->current_node, target_node, &route_cost_s)) {
        return false;
    }

    state->current_node = target_node;
    state->time_elapsed_s += route_cost_s;
    return true;
}

static bool validate_pick_resource(const app_match_state_t *state,
                                   const app_plan_action_t *action) {
    uint8_t slot_bit = 0u;

    if (state == NULL || action == NULL || action->branch_id >= BRANCH_ID_T_COUNT ||
        action->slot_index > 1u) {
        return false;
    }
    if ((state->locks_cleared_mask & (uint8_t)(1u << action->branch_id)) == 0u) {
        return false;
    }

    slot_bit = slot_bit_index(action->branch_id, action->slot_index);
    if ((state->picked_slots_mask & (uint8_t)(1u << slot_bit)) != 0u) {
        return false;
    }
    if (action->slot_index == 1u) {
        /* Slot 2 is only legal once slot 1 on the same branch was already picked. */
        const uint8_t first_slot_bit = slot_bit_index(action->branch_id, 0u);
        if ((state->picked_slots_mask & (uint8_t)(1u << first_slot_bit)) == 0u) {
            return false;
        }
    }
    if (total_carried_items(state) >= APP_MATCH_STATE_CARRY_CAPACITY) {
        return false;
    }

    return true;
}

static void update_completion(app_match_state_t *state) {
    const uint8_t all_locks_mask = (uint8_t)((1u << BRANCH_ID_T_COUNT) - 1u);
    if (state->current_node == NODE_START && state->locks_cleared_mask == all_locks_mask &&
        state->placed_resource_count == 8u) {
        state->completed = true;
    }
}

bool app_match_state_init(app_match_state_t *state, uint16_t layout_id) {
    if (state == NULL || layout_id >= g_layout_count) {
        return false;
    }

    memset(state, 0, sizeof(*state));
    state->layout_id = layout_id;
    state->current_node = NODE_START;
    return true;
}

bool app_match_state_apply_success(app_match_state_t *state, const app_plan_action_t *action,
                                   node_id_t target_node) {
    if (state == NULL || action == NULL || target_node >= NODE_ID_T_COUNT) {
        return false;
    }
    if (!advance_to_target(state, target_node)) {
        return false;
    }

    switch (action->type) {
    case ACT_PICK_LOCK:
        if (action->branch_id >= BRANCH_ID_T_COUNT) {
            return false;
        }
        if ((state->locks_cleared_mask & (uint8_t)(1u << action->branch_id)) != 0u) {
            return false;
        }
        if (total_carried_items(state) >= APP_MATCH_STATE_CARRY_CAPACITY) {
            return false;
        }
        state->held_locks_mask |= (uint8_t)(1u << action->branch_id);
        state->held_lock_branch_ids[state->held_lock_count] = action->branch_id;
        state->held_lock_count = (uint8_t)(state->held_lock_count + 1u);
        state->time_elapsed_s += APP_MATCH_STATE_PICKUP_S;
        break;
    case ACT_DROP_LOCK:
        if (action->branch_id >= BRANCH_ID_T_COUNT) {
            return false;
        }
        if ((state->held_locks_mask & (uint8_t)(1u << action->branch_id)) == 0u) {
            return false;
        }
        state->held_locks_mask &= (uint8_t) ~(1u << action->branch_id);
        for (uint8_t lock_index = 0u; lock_index < state->held_lock_count; ++lock_index) {
            if (state->held_lock_branch_ids[lock_index] == action->branch_id) {
                for (uint8_t shift = lock_index; shift + 1u < state->held_lock_count; ++shift) {
                    state->held_lock_branch_ids[shift] = state->held_lock_branch_ids[shift + 1u];
                }
                state->held_lock_count = (uint8_t)(state->held_lock_count - 1u);
                break;
            }
        }
        state->locks_cleared_mask |= (uint8_t)(1u << action->branch_id);
        state->time_elapsed_s += APP_MATCH_STATE_DROP_S;
        break;
    case ACT_PICK_RESOURCE: {
        const uint8_t slot_bit = slot_bit_index(action->branch_id, action->slot_index);
        const uint8_t color =
            g_layouts[state->layout_id].slots[action->branch_id][action->slot_index];

        if (!validate_pick_resource(state, action) || color >= COLOR_ID_T_COUNT) {
            return false;
        }

        state->picked_slots_mask |= (uint8_t)(1u << slot_bit);
        state->inventory_items[state->inventory_count].color_id = color;
        state->inventory_items[state->inventory_count].source_branch_id = action->branch_id;
        state->inventory_count = (uint8_t)(state->inventory_count + 1u);
        state->carried_resource_counts[color] =
            (uint8_t)(state->carried_resource_counts[color] + 1u);
        state->time_elapsed_s += APP_MATCH_STATE_PICKUP_S;
        break;
    }
    case ACT_DROP_RESOURCE:
        if (action->color_id >= COLOR_ID_T_COUNT ||
            state->carried_resource_counts[action->color_id] == 0u) {
            return false;
        }
        for (uint8_t item_index = 0u; item_index < state->inventory_count; ++item_index) {
            if (state->inventory_items[item_index].color_id == action->color_id) {
                for (uint8_t shift = item_index; shift + 1u < state->inventory_count; ++shift) {
                    state->inventory_items[shift] = state->inventory_items[shift + 1u];
                }
                state->inventory_count = (uint8_t)(state->inventory_count - 1u);
                break;
            }
        }
        state->carried_resource_counts[action->color_id] =
            (uint8_t)(state->carried_resource_counts[action->color_id] - 1u);
        state->placed_resource_count = (uint8_t)(state->placed_resource_count + 1u);
        state->time_elapsed_s += APP_MATCH_STATE_DROP_S;
        break;
    case ACT_RETURN_START:
        break;
    case ACT_END_ROUND:
        state->completed = true;
        break;
    default:
        return false;
    }

    state->plan_step_index = (uint8_t)(state->plan_step_index + 1u);
    update_completion(state);
    return true;
}

bool app_match_state_apply_pick_resource_start(app_match_state_t *state,
                                               const app_plan_action_t *action,
                                               node_id_t target_node) {
    uint8_t slot_bit = 0u;

    if (state == NULL || action == NULL || action->type != ACT_PICK_RESOURCE ||
        target_node >= NODE_ID_T_COUNT || !validate_pick_resource(state, action)) {
        return false;
    }
    slot_bit = slot_bit_index(action->branch_id, action->slot_index);
    if (!advance_to_target(state, target_node)) {
        return false;
    }

    state->picked_slots_mask |= (uint8_t)(1u << slot_bit);
    state->time_elapsed_s += APP_MATCH_STATE_PICKUP_S;
    state->plan_step_index = (uint8_t)(state->plan_step_index + 1u);
    update_completion(state);
    return true;
}

bool app_match_state_apply_pick_reveal(app_match_state_t *state, uint8_t branch_id,
                                       uint8_t slot_index, uint8_t color_id) {
    const uint8_t slot_bit = slot_bit_index(branch_id, slot_index);

    if (state == NULL || branch_id >= BRANCH_ID_T_COUNT || slot_index > 1u ||
        color_id >= COLOR_ID_T_COUNT ||
        total_carried_items(state) > APP_MATCH_STATE_CARRY_CAPACITY ||
        (state->picked_slots_mask & (uint8_t)(1u << slot_bit)) == 0u ||
        state->inventory_count >= APP_MATCH_STATE_CARRY_CAPACITY) {
        return false;
    }

    state->inventory_items[state->inventory_count].color_id = color_id;
    state->inventory_items[state->inventory_count].source_branch_id = branch_id;
    state->inventory_count = (uint8_t)(state->inventory_count + 1u);
    state->carried_resource_counts[color_id] =
        (uint8_t)(state->carried_resource_counts[color_id] + 1u);
    return true;
}
