#include <stddef.h>

#include "app_match.h"

void app_match_init(app_match_t *match) {
    if (match == NULL) {
        return;
    }

    app_match_state_init(&match->state);
    app_nav_fsm_init(&match->nav);
    app_manipulator_init(&match->manipulator);
    app_fallback_init(&match->fallback);
}

bool app_match_begin(app_match_t *match) {
    if (match == NULL) {
        return false;
    }

    return app_match_state_transition(&match->state, APP_MATCH_STATE_READY);
}

bool app_match_complete(app_match_t *match) {
    if (match == NULL) {
        return false;
    }

    return app_match_state_transition(&match->state, APP_MATCH_STATE_FINISHED);
}
