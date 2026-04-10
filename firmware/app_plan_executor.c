#include <stddef.h>

#include "app_bus_live_policy.h"
#include "app_match_state.h"
#include "app_plan_executor.h"

/* Map the public mode enum to the matching generated simulator plan table. */
static const plan_desc_t *select_plan_table(app_plan_mode_t mode) {
    switch (mode) {
    case APP_PLAN_MODE_OMNISCIENT:
        return g_plan_table;
    case APP_PLAN_MODE_BUS_ROUTE:
        return g_plan_table_bus_route;
    case APP_PLAN_MODE_BUS_LIVE:
    default:
        return NULL;
    }
}

static void decode_action(const plan_action_t *raw_action, app_plan_action_t *action) {
    /* Generated tables use compact args; the app layer wants explicit decoded fields. */
    action->type = (action_type_t)raw_action->type;
    action->branch_id = 0u;
    action->color_id = COLOR_ID_T_COUNT;
    action->slot_index = 0u;

    switch (action->type) {
    case ACT_PICK_LOCK:
    case ACT_DROP_LOCK:
        action->branch_id = raw_action->arg0;
        break;
    case ACT_PICK_RESOURCE:
        action->branch_id = raw_action->arg0;
        action->slot_index = raw_action->arg1;
        break;
    case ACT_DROP_RESOURCE:
        action->color_id = raw_action->arg0;
        break;
    case ACT_RETURN_START:
    case ACT_END_ROUND:
    default:
        break;
    }
}

bool app_plan_executor_get_action(app_plan_mode_t mode, uint16_t layout_id, uint8_t step_index,
                                  app_plan_action_t *action) {
    const plan_desc_t *plan_table = select_plan_table(mode);
    if (plan_table == NULL || action == NULL || layout_id >= g_layout_count) {
        return false;
    }

    const plan_desc_t *plan = &plan_table[layout_id];
    if (step_index >= plan->action_count) {
        return false;
    }

    decode_action(&plan->actions[step_index], action);
    if (action->type == ACT_PICK_RESOURCE) {
        action->color_id = g_layouts[layout_id].slots[action->branch_id][action->slot_index];
    }
    return true;
}

bool app_plan_executor_get_action_for_state(app_plan_mode_t mode,
                                            const struct app_match_state *state,
                                            const struct app_bus_live_knowledge *knowledge,
                                            app_plan_action_t *action) {
    const app_match_state_t *typed_state = (const app_match_state_t *)state;
    const app_bus_live_knowledge_t *typed_knowledge = (const app_bus_live_knowledge_t *)knowledge;

    if (state == NULL || action == NULL) {
        return false;
    }

    if (mode == APP_PLAN_MODE_BUS_LIVE) {
        return app_bus_live_policy_next_action(typed_state, typed_knowledge, action);
    }

    return app_plan_executor_get_action(mode, typed_state->layout_id, typed_state->plan_step_index,
                                        action);
}
