#ifndef APP_MANIPULATOR_H
#define APP_MANIPULATOR_H

#include <stdbool.h>

typedef enum {
    APP_MANIPULATOR_IDLE = 0,
    APP_MANIPULATOR_BUSY,
    APP_MANIPULATOR_HOLDING,
} app_manipulator_state_t;

typedef enum {
    APP_MANIPULATOR_COMMAND_NONE = 0,
    APP_MANIPULATOR_COMMAND_PICK,
    APP_MANIPULATOR_COMMAND_PLACE,
    APP_MANIPULATOR_COMMAND_RESET,
} app_manipulator_command_t;

typedef struct {
    app_manipulator_state_t state;
} app_manipulator_t;

void app_manipulator_init(app_manipulator_t *manipulator);
bool app_manipulator_apply(app_manipulator_t *manipulator, app_manipulator_command_t command);

#endif
