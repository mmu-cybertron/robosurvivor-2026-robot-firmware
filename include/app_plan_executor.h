#ifndef APP_PLAN_EXECUTOR_H
#define APP_PLAN_EXECUTOR_H

#include <stdbool.h>
#include <stdint.h>

struct app_match_state;
struct app_bus_live_knowledge;

#include "generated_plan_table.h"
#include "generated_plan_table_bus_route.h"

/* Runtime-selectable imported plan families. */
typedef enum {
    APP_PLAN_MODE_OMNISCIENT = 0,
    APP_PLAN_MODE_BUS_ROUTE = 1,
    APP_PLAN_MODE_BUS_LIVE = 2,
} app_plan_mode_t;

typedef struct {
    action_type_t type;
    uint8_t branch_id;
    uint8_t color_id;
    uint8_t slot_index;
} app_plan_action_t;

/* Decode one action from the generated plan tables for the chosen layout. */
bool app_plan_executor_get_action(app_plan_mode_t mode, uint16_t layout_id, uint8_t step_index,
                                  app_plan_action_t *action);
bool app_plan_executor_get_action_for_state(app_plan_mode_t mode,
                                            const struct app_match_state *state,
                                            const struct app_bus_live_knowledge *knowledge,
                                            app_plan_action_t *action);

#endif
