#include <float.h>
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "app_bus_live_policy.h"
#include "app_route.h"
#include "app_router.h"

#define APP_BUS_TIMEOUT_S 600.0f
#define APP_BUS_PICKUP_S 1.2f
#define APP_BUS_DROP_S 1.0f
#define APP_BUS_CHEAP_REMAINING_CARGO_THRESHOLD_S 14.0f

static const uint8_t k_branch_resource_points[BRANCH_ID_T_COUNT] = {
    20u,
    50u,
    40u,
    30u,
};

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

static float max_nonzero(float value) {
    return value > 0.001f ? value : 0.001f;
}

static float travel_seconds(node_id_t from_node, node_id_t to_node) {
    float cost_s = 0.0f;

    if (!app_router_cost_get(from_node, to_node, &cost_s)) {
        return FLT_MAX;
    }

    return cost_s;
}

static bool is_lock_cleared(const app_match_state_t *state, uint8_t branch_id) {
    return (state->locks_cleared_mask & (uint8_t)(1u << branch_id)) != 0u;
}

static bool is_slot_picked(const app_match_state_t *state, uint8_t branch_id, uint8_t slot_index) {
    const uint8_t bit_index = (uint8_t)(branch_id * 2u + slot_index);
    return (state->picked_slots_mask & (uint8_t)(1u << bit_index)) != 0u;
}

static bool color_drop_at_current_zone(const app_match_state_t *state, app_plan_action_t *action) {
    uint8_t zone_color = COLOR_ID_T_COUNT;

    if (!app_route_color_zone_for_node(state->current_node, &zone_color)) {
        return false;
    }

    for (uint8_t item_index = 0u; item_index < state->inventory_count; ++item_index) {
        if (state->inventory_items[item_index].color_id == zone_color) {
            action->type = ACT_DROP_RESOURCE;
            action->color_id = zone_color;
            action->branch_id = 0u;
            action->slot_index = 0u;
            return true;
        }
    }

    return false;
}

static bool choose_next_locked(const app_match_state_t *state, const uint8_t *blocked_branches,
                               uint8_t blocked_count, uint8_t *branch_id_out) {
    float best_score = -FLT_MAX;
    bool found = false;

    for (uint8_t branch_id = 0u; branch_id < BRANCH_ID_T_COUNT; ++branch_id) {
        bool is_blocked = false;

        if (is_lock_cleared(state, branch_id)) {
            continue;
        }

        for (uint8_t blocked_index = 0u; blocked_index < blocked_count; ++blocked_index) {
            if (blocked_branches != NULL && blocked_branches[blocked_index] == branch_id) {
                is_blocked = true;
                break;
            }
        }
        if (is_blocked) {
            continue;
        }

        {
            node_id_t black_zone = NODE_BLACK_ZONE;
            const float to_lock =
                travel_seconds(state->current_node, k_branch_lock_nodes[branch_id]);
            float to_black = 0.0f;
            float total_time = 0.0f;
            float score = 0.0f;

            if (!app_router_nearest_black_zone(k_branch_lock_nodes[branch_id], &black_zone)) {
                continue;
            }

            to_black = travel_seconds(k_branch_lock_nodes[branch_id], black_zone);
            total_time = to_lock + APP_BUS_PICKUP_S + to_black + APP_BUS_DROP_S;
            score = (float)(k_branch_resource_points[branch_id] * 2u) / max_nonzero(total_time);

            if (!found || score > best_score) {
                best_score = score;
                *branch_id_out = branch_id;
                found = true;
            }
        }
    }

    return found;
}

static bool choose_drop_color(const app_match_state_t *state, app_plan_action_t *action) {
    uint8_t counts[COLOR_ID_T_COUNT] = {0};
    uint16_t points[COLOR_ID_T_COUNT] = {0};
    uint8_t recency_rank[COLOR_ID_T_COUNT] = {0};
    float best_score = -FLT_MAX;
    int best_color = -1;

    for (uint8_t item_index = 0u; item_index < state->inventory_count; ++item_index) {
        const app_match_inventory_item_t *item = &state->inventory_items[item_index];

        if (item->color_id >= COLOR_ID_T_COUNT || item->source_branch_id >= BRANCH_ID_T_COUNT) {
            continue;
        }

        counts[item->color_id] = (uint8_t)(counts[item->color_id] + 1u);
        points[item->color_id] =
            (uint16_t)(points[item->color_id] + k_branch_resource_points[item->source_branch_id]);
        if (recency_rank[item->color_id] == 0u) {
            recency_rank[item->color_id] = (uint8_t)(state->inventory_count - item_index);
        }
    }

    for (uint8_t color_id = 0u; color_id < COLOR_ID_T_COUNT; ++color_id) {
        float travel = 0.0f;
        float score = 0.0f;

        if (counts[color_id] == 0u) {
            continue;
        }

        travel = travel_seconds(state->current_node, k_color_zone_nodes[color_id]) + APP_BUS_DROP_S;
        score = ((float)points[color_id] + (float)counts[color_id] * 0.25f) / max_nonzero(travel);

        if (best_color < 0 || score > best_score ||
            (fabsf(score - best_score) < 1e-6f &&
             recency_rank[color_id] > recency_rank[(uint8_t)best_color])) {
            best_score = score;
            best_color = (int)color_id;
        }
    }

    if (best_color < 0) {
        return false;
    }

    action->type = ACT_DROP_RESOURCE;
    action->color_id = (uint8_t)best_color;
    action->branch_id = 0u;
    action->slot_index = 0u;
    return true;
}

static bool should_chain_second_lock_before_drop(const app_match_state_t *state,
                                                 uint8_t held_branch_id,
                                                 uint8_t candidate_branch_id) {
    node_id_t drop_now_zone = NODE_BLACK_ZONE;
    node_id_t candidate_drop_zone = NODE_BLACK_ZONE;
    const node_id_t candidate_lock_node = k_branch_lock_nodes[candidate_branch_id];
    float cur_to_black = 0.0f;
    float black_to_candidate = 0.0f;
    float candidate_to_black = 0.0f;
    float cur_to_candidate = 0.0f;
    float drop_now_then_fetch_second = 0.0f;
    float pick_second_then_drop_both = 0.0f;

    (void)held_branch_id;

    if (!app_router_nearest_black_zone(state->current_node, &drop_now_zone) ||
        !app_router_nearest_black_zone(candidate_lock_node, &candidate_drop_zone)) {
        return false;
    }

    cur_to_black = travel_seconds(state->current_node, drop_now_zone);
    black_to_candidate = travel_seconds(drop_now_zone, candidate_lock_node);
    candidate_to_black = travel_seconds(candidate_lock_node, candidate_drop_zone);
    cur_to_candidate = travel_seconds(state->current_node, candidate_lock_node);

    drop_now_then_fetch_second = cur_to_black + APP_BUS_DROP_S + black_to_candidate +
                                 APP_BUS_PICKUP_S + candidate_to_black + APP_BUS_DROP_S;
    pick_second_then_drop_both =
        cur_to_candidate + APP_BUS_PICKUP_S + candidate_to_black + APP_BUS_DROP_S + APP_BUS_DROP_S;

    return pick_second_then_drop_both < drop_now_then_fetch_second;
}

static float score_resource_pickup(const app_match_state_t *state,
                                   const app_bus_live_knowledge_t *knowledge, uint8_t branch_id,
                                   uint8_t slot_index) {
    const node_id_t slot_node = k_branch_slot_nodes[branch_id][slot_index];
    const app_policy_known_color_t known_color = knowledge->known_slots[branch_id][slot_index];
    const float to_slot = travel_seconds(state->current_node, slot_node) + APP_BUS_PICKUP_S;
    const float branch_points = (float)k_branch_resource_points[branch_id];
    const float slot_order_bonus = slot_index == 0u ? 4.0f : 1.5f;

    if (known_color != APP_POLICY_COLOR_UNKNOWN) {
        const float to_zone =
            travel_seconds(slot_node, k_color_zone_nodes[known_color]) + APP_BUS_DROP_S;
        return (branch_points + 5.0f + slot_order_bonus) / max_nonzero(to_slot + to_zone);
    }

    return (branch_points + slot_order_bonus) / max_nonzero(to_slot);
}

static bool choose_next_pick(const app_match_state_t *state,
                             const app_bus_live_knowledge_t *knowledge, app_plan_action_t *action) {
    float best_score = -FLT_MAX;
    bool found = false;

    for (uint8_t branch_id = 0u; branch_id < BRANCH_ID_T_COUNT; ++branch_id) {
        if (!is_lock_cleared(state, branch_id)) {
            continue;
        }

        for (uint8_t slot_index = 0u; slot_index < 2u; ++slot_index) {
            float score = 0.0f;

            if (is_slot_picked(state, branch_id, slot_index)) {
                continue;
            }
            if (slot_index == 1u && !is_slot_picked(state, branch_id, 0u)) {
                continue;
            }

            score = score_resource_pickup(state, knowledge, branch_id, slot_index);
            if (!found || score > best_score) {
                best_score = score;
                action->type = ACT_PICK_RESOURCE;
                action->branch_id = branch_id;
                action->slot_index = slot_index;
                action->color_id = COLOR_ID_T_COUNT;
                found = true;
            }
        }
    }

    return found;
}

void app_bus_live_knowledge_init(app_bus_live_knowledge_t *knowledge) {
    if (knowledge == NULL) {
        return;
    }

    for (uint8_t branch_id = 0u; branch_id < BRANCH_ID_T_COUNT; ++branch_id) {
        for (uint8_t slot_index = 0u; slot_index < 2u; ++slot_index) {
            knowledge->known_slots[branch_id][slot_index] = APP_POLICY_COLOR_UNKNOWN;
        }
    }

    knowledge->should_finish_cheap_remaining_cargo = false;
    knowledge->cheap_remaining_cargo_color = COLOR_ID_T_COUNT;
}

bool app_bus_live_policy_next_action(const app_match_state_t *state,
                                     const app_bus_live_knowledge_t *knowledge,
                                     app_plan_action_t *action) {
    uint8_t next_branch = 0u;
    float remaining_time_s = 0.0f;

    if (state == NULL || knowledge == NULL || action == NULL) {
        return false;
    }

    remaining_time_s = APP_BUS_TIMEOUT_S - state->time_elapsed_s;
    if (remaining_time_s < 0.0f) {
        remaining_time_s = 0.0f;
    }

    if (state->held_lock_count > 0u) {
        if (state->held_lock_count == 1u && state->inventory_count == 0u &&
            APP_MATCH_STATE_CARRY_CAPACITY >= 2u &&
            choose_next_locked(state, state->held_lock_branch_ids, state->held_lock_count,
                               &next_branch) &&
            should_chain_second_lock_before_drop(state, state->held_lock_branch_ids[0],
                                                 next_branch)) {
            action->type = ACT_PICK_LOCK;
            action->branch_id = next_branch;
            action->color_id = 0u;
            action->slot_index = 0u;
            return true;
        }

        action->type = ACT_DROP_LOCK;
        action->branch_id = state->held_lock_branch_ids[0];
        action->color_id = 0u;
        action->slot_index = 0u;
        return true;
    }

    if (color_drop_at_current_zone(state, action)) {
        return true;
    }

    if (knowledge->should_finish_cheap_remaining_cargo && state->inventory_count == 1u) {
        const uint8_t remaining_color = state->inventory_items[0].color_id;
        if (remaining_color < COLOR_ID_T_COUNT &&
            knowledge->cheap_remaining_cargo_color == remaining_color &&
            travel_seconds(state->current_node, k_color_zone_nodes[remaining_color]) +
                    APP_BUS_DROP_S <=
                APP_BUS_CHEAP_REMAINING_CARGO_THRESHOLD_S) {
            action->type = ACT_DROP_RESOURCE;
            action->color_id = remaining_color;
            action->branch_id = 0u;
            action->slot_index = 0u;
            return true;
        }
    }

    if (choose_next_locked(state, NULL, 0u, &next_branch)) {
        action->type = ACT_PICK_LOCK;
        action->branch_id = next_branch;
        action->color_id = 0u;
        action->slot_index = 0u;
        return true;
    }

    if (state->inventory_count >= APP_MATCH_STATE_CARRY_CAPACITY) {
        return choose_drop_color(state, action);
    }

    if (choose_next_pick(state, knowledge, action)) {
        return true;
    }

    if (state->inventory_count > 0u) {
        return choose_drop_color(state, action);
    }

    if (state->placed_resource_count == 8u) {
        action->type = state->current_node == NODE_START ? ACT_END_ROUND : ACT_RETURN_START;
        action->branch_id = 0u;
        action->color_id = 0u;
        action->slot_index = 0u;
        return true;
    }

    (void)remaining_time_s;
    action->type = ACT_END_ROUND;
    action->branch_id = 0u;
    action->color_id = 0u;
    action->slot_index = 0u;
    return true;
}
