#include <stddef.h>

#include "app_manipulator.h"

void app_manipulator_init(app_manipulator_t *manipulator) {
    if (manipulator == NULL) {
        return;
    }

    manipulator->state = APP_MANIPULATOR_IDLE;
}

bool app_manipulator_apply(app_manipulator_t *manipulator, app_manipulator_command_t command) {
    if (manipulator == NULL) {
        return false;
    }

    switch (command) {
    case APP_MANIPULATOR_COMMAND_PICK:
        manipulator->state = APP_MANIPULATOR_BUSY;
        return true;
    case APP_MANIPULATOR_COMMAND_PLACE:
        manipulator->state = APP_MANIPULATOR_HOLDING;
        return true;
    case APP_MANIPULATOR_COMMAND_RESET:
        manipulator->state = APP_MANIPULATOR_IDLE;
        return true;
    case APP_MANIPULATOR_COMMAND_NONE:
    default:
        return false;
    }
}
