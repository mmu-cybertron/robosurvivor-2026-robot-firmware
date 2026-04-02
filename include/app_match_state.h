#ifndef APP_MATCH_STATE_H
#define APP_MATCH_STATE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    APP_MATCH_STATE_PRESTART = 0,
    APP_MATCH_STATE_READY,
    APP_MATCH_STATE_RUNNING,
    APP_MATCH_STATE_FINISHED,
} app_match_state_kind_t;

typedef struct {
    app_match_state_kind_t kind;
    uint8_t elapsed_ticks;
} app_match_state_t;

void app_match_state_init(app_match_state_t *state);
bool app_match_state_transition(app_match_state_t *state, app_match_state_kind_t next);

#endif
