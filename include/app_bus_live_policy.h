#ifndef APP_BUS_LIVE_POLICY_H
#define APP_BUS_LIVE_POLICY_H

#include <stdbool.h>

#include "app_match_state.h"

typedef enum {
    APP_POLICY_COLOR_RED = COLOR_RED,
    APP_POLICY_COLOR_YELLOW = COLOR_YELLOW,
    APP_POLICY_COLOR_BLUE = COLOR_BLUE,
    APP_POLICY_COLOR_GREEN = COLOR_GREEN,
    APP_POLICY_COLOR_UNKNOWN = COLOR_ID_T_COUNT,
} app_policy_known_color_t;

typedef struct app_bus_live_knowledge {
    app_policy_known_color_t known_slots[BRANCH_ID_T_COUNT][2];
    bool should_finish_cheap_remaining_cargo;
    uint8_t cheap_remaining_cargo_color;
} app_bus_live_knowledge_t;

void app_bus_live_knowledge_init(app_bus_live_knowledge_t *knowledge);
bool app_bus_live_policy_next_action(const app_match_state_t *state,
                                     const app_bus_live_knowledge_t *knowledge,
                                     app_plan_action_t *action);

#endif
