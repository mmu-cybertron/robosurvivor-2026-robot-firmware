#ifndef APP_FALLBACK_H
#define APP_FALLBACK_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    APP_FALLBACK_IDLE = 0,
    APP_FALLBACK_ROUTE_RECOVERY,
    APP_FALLBACK_MANIPULATOR_RECOVERY,
    APP_FALLBACK_ABORTED,
} app_fallback_mode_t;

typedef struct {
    app_fallback_mode_t mode;
    uint8_t attempts;
} app_fallback_t;

void app_fallback_init(app_fallback_t *fallback);
bool app_fallback_on_failure(app_fallback_t *fallback);
bool app_fallback_on_success(app_fallback_t *fallback);

#endif
