#include <stddef.h>

#include "app_match_state.h"

void app_match_state_init(app_match_state_t *state) {
    if (state == NULL) {
        return;
    }

    state->kind = APP_MATCH_STATE_PRESTART;
    state->elapsed_ticks = 0u;
}

bool app_match_state_transition(app_match_state_t *state, app_match_state_kind_t next) {
    if (state == NULL) {
        return false;
    }

    switch (state->kind) {
    case APP_MATCH_STATE_PRESTART:
        if (next == APP_MATCH_STATE_READY) {
            state->kind = next;
            return true;
        }
        return false;
    case APP_MATCH_STATE_READY:
        if (next == APP_MATCH_STATE_RUNNING) {
            state->kind = next;
            return true;
        }
        return false;
    case APP_MATCH_STATE_RUNNING:
        if (next == APP_MATCH_STATE_FINISHED) {
            state->kind = next;
            return true;
        }
        return false;
    case APP_MATCH_STATE_FINISHED:
        return false;
    default:
        return false;
    }
}
