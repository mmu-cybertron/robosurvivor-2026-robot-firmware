#ifndef APP_NAV_FSM_H
#define APP_NAV_FSM_H

#include <stdbool.h>

typedef enum {
    APP_NAV_PHASE_IDLE = 0,
    APP_NAV_PHASE_ALIGN,
    APP_NAV_PHASE_DRIVE,
    APP_NAV_PHASE_STOP,
} app_nav_phase_t;

typedef enum {
    APP_NAV_EVENT_START = 0,
    APP_NAV_EVENT_ALIGNED,
    APP_NAV_EVENT_ARRIVED,
    APP_NAV_EVENT_RESET,
} app_nav_event_t;

typedef struct {
    app_nav_phase_t phase;
} app_nav_fsm_t;

void app_nav_fsm_init(app_nav_fsm_t *fsm);
bool app_nav_fsm_dispatch(app_nav_fsm_t *fsm, app_nav_event_t event);

#endif
