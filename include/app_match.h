#ifndef APP_MATCH_H
#define APP_MATCH_H

#include "app_fallback.h"
#include "app_manipulator.h"
#include "app_match_state.h"
#include "app_nav_fsm.h"

typedef struct {
    app_match_state_t state;
    app_nav_fsm_t nav;
    app_manipulator_t manipulator;
    app_fallback_t fallback;
} app_match_t;

void app_match_init(app_match_t *match);
bool app_match_begin(app_match_t *match);
bool app_match_complete(app_match_t *match);

#endif
