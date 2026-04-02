#include <stddef.h>

#include "app_nav_fsm.h"

void app_nav_fsm_init(app_nav_fsm_t *fsm) {
    if (fsm == NULL) {
        return;
    }

    fsm->phase = APP_NAV_PHASE_IDLE;
}

bool app_nav_fsm_dispatch(app_nav_fsm_t *fsm, app_nav_event_t event) {
    if (fsm == NULL) {
        return false;
    }

    switch (fsm->phase) {
    case APP_NAV_PHASE_IDLE:
        if (event == APP_NAV_EVENT_START) {
            fsm->phase = APP_NAV_PHASE_ALIGN;
            return true;
        }
        return false;
    case APP_NAV_PHASE_ALIGN:
        if (event == APP_NAV_EVENT_ALIGNED) {
            fsm->phase = APP_NAV_PHASE_DRIVE;
            return true;
        }
        if (event == APP_NAV_EVENT_RESET) {
            fsm->phase = APP_NAV_PHASE_IDLE;
            return true;
        }
        return false;
    case APP_NAV_PHASE_DRIVE:
        if (event == APP_NAV_EVENT_ARRIVED) {
            fsm->phase = APP_NAV_PHASE_STOP;
            return true;
        }
        if (event == APP_NAV_EVENT_RESET) {
            fsm->phase = APP_NAV_PHASE_IDLE;
            return true;
        }
        return false;
    case APP_NAV_PHASE_STOP:
        if (event == APP_NAV_EVENT_RESET) {
            fsm->phase = APP_NAV_PHASE_IDLE;
            return true;
        }
        return false;
    default:
        return false;
    }
}
