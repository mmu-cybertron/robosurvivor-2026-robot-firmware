#ifndef APP_MATCH_STATE_H
#define APP_MATCH_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "app_plan_executor.h"
#include "generated_layouts.h"
#include "generated_routes.h"

#define APP_MATCH_STATE_CARRY_CAPACITY 2u

/* Minimal logical state needed to replay a match without hardware feedback. */
typedef struct {
    uint8_t color_id;
    uint8_t source_branch_id;
} app_match_inventory_item_t;

typedef struct app_match_state {
    uint16_t layout_id;
    node_id_t current_node;
    uint8_t locks_cleared_mask;
    uint8_t held_locks_mask;
    uint8_t held_lock_count;
    uint8_t held_lock_branch_ids[APP_MATCH_STATE_CARRY_CAPACITY];
    uint8_t picked_slots_mask;
    uint8_t inventory_count;
    app_match_inventory_item_t inventory_items[APP_MATCH_STATE_CARRY_CAPACITY];
    uint8_t carried_resource_counts[COLOR_ID_T_COUNT];
    uint8_t placed_resource_count;
    uint8_t plan_step_index;
    float time_elapsed_s;
    bool completed;
} app_match_state_t;

bool app_match_state_init(app_match_state_t *state, uint16_t layout_id);
/* Apply one successful high-level action to the logical match snapshot. */
bool app_match_state_apply_success(app_match_state_t *state, const app_plan_action_t *action,
                                   node_id_t target_node);
bool app_match_state_apply_pick_resource_start(app_match_state_t *state,
                                               const app_plan_action_t *action,
                                               node_id_t target_node);
bool app_match_state_apply_pick_reveal(app_match_state_t *state, uint8_t branch_id,
                                       uint8_t slot_index, uint8_t color_id);

#endif
