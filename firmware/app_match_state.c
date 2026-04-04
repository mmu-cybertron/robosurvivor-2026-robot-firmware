#include <stddef.h>
#include <string.h>

#include "app_match_state.h"

/* Carry capacity counts both black locks and colored resources. */
static uint8_t total_carried_items(const app_match_state_t *state) {
    uint8_t total = 0u;
    for (uint8_t color = 0u; color < COLOR_ID_T_COUNT; ++color) {
        total = (uint8_t)(total + state->carried_resource_counts[color]);
    }

    for (uint8_t branch = 0u; branch < BRANCH_ID_T_COUNT; ++branch) {
        if ((state->held_locks_mask & (uint8_t)(1u << branch)) != 0u) {
            total = (uint8_t)(total + 1u);
        }
    }

    return total;
}

static uint8_t slot_bit_index(uint8_t branch_id, uint8_t slot_index) {
    return (uint8_t)(branch_id * 2u + slot_index);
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

    state->current_node = target_node;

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
        break;
    case ACT_DROP_LOCK:
        if (action->branch_id >= BRANCH_ID_T_COUNT) {
            return false;
        }
        if ((state->held_locks_mask & (uint8_t)(1u << action->branch_id)) == 0u) {
            return false;
        }
        state->held_locks_mask &= (uint8_t) ~(1u << action->branch_id);
        state->locks_cleared_mask |= (uint8_t)(1u << action->branch_id);
        break;
    case ACT_PICK_RESOURCE: {
        if (action->branch_id >= BRANCH_ID_T_COUNT || action->slot_index > 1u) {
            return false;
        }
        if ((state->locks_cleared_mask & (uint8_t)(1u << action->branch_id)) == 0u) {
            return false;
        }
        const uint8_t slot_bit = slot_bit_index(action->branch_id, action->slot_index);
        if ((state->picked_slots_mask & (uint8_t)(1u << slot_bit)) != 0u) {
            return false;
        }
        if (action->slot_index == 1u) {
            /* Slot 2 is only reachable once slot 1 on the same branch was picked first. */
            const uint8_t first_slot_bit = slot_bit_index(action->branch_id, 0u);
            if ((state->picked_slots_mask & (uint8_t)(1u << first_slot_bit)) == 0u) {
                return false;
            }
        }
        if (total_carried_items(state) >= APP_MATCH_STATE_CARRY_CAPACITY) {
            return false;
        }
        const uint8_t color =
            g_layouts[state->layout_id].slots[action->branch_id][action->slot_index];
        if (color >= COLOR_ID_T_COUNT) {
            return false;
        }
        state->picked_slots_mask |= (uint8_t)(1u << slot_bit);
        state->carried_resource_counts[color] =
            (uint8_t)(state->carried_resource_counts[color] + 1u);
        break;
    }
    case ACT_DROP_RESOURCE:
        if (action->color_id >= COLOR_ID_T_COUNT ||
            state->carried_resource_counts[action->color_id] == 0u) {
            return false;
        }
        state->carried_resource_counts[action->color_id] =
            (uint8_t)(state->carried_resource_counts[action->color_id] - 1u);
        state->placed_resource_count = (uint8_t)(state->placed_resource_count + 1u);
        break;
    case ACT_RETURN_START:
        break;
    case ACT_END_ROUND:
    default:
        return false;
    }

    state->plan_step_index = (uint8_t)(state->plan_step_index + 1u);
    update_completion(state);
    return true;
}
