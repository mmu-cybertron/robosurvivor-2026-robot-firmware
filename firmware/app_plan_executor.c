#include <stddef.h>

#include "app_plan_executor.h"

/* Map the public mode enum to the matching generated simulator plan table. */
static const plan_desc_t *select_plan_table(app_plan_mode_t mode) {
    switch (mode) {
    case APP_PLAN_MODE_OMNISCIENT:
        return g_plan_table;
    case APP_PLAN_MODE_BUS_ROUTE:
        return g_plan_table_bus_route;
    default:
        return NULL;
    }
}

static void decode_action(const plan_action_t *raw_action, app_plan_action_t *action) {
    /* Generated tables use compact args; the app layer wants explicit decoded fields. */
    action->type = (action_type_t)raw_action->type;
    action->branch_id = 0u;
    action->color_id = 0u;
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
    return true;
}
