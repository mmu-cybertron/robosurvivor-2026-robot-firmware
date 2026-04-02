#include <stddef.h>

#include "app_fallback.h"

void app_fallback_init(app_fallback_t *fallback) {
    if (fallback == NULL) {
        return;
    }

    fallback->mode = APP_FALLBACK_IDLE;
    fallback->attempts = 0u;
}

bool app_fallback_on_failure(app_fallback_t *fallback) {
    if (fallback == NULL) {
        return false;
    }

    if (fallback->attempts == 0u) {
        fallback->mode = APP_FALLBACK_ROUTE_RECOVERY;
        fallback->attempts = 1u;
        return true;
    }

    if (fallback->attempts == 1u) {
        fallback->mode = APP_FALLBACK_MANIPULATOR_RECOVERY;
        fallback->attempts = 2u;
        return true;
    }

    fallback->mode = APP_FALLBACK_ABORTED;
    fallback->attempts = 3u;
    return false;
}

bool app_fallback_on_success(app_fallback_t *fallback) {
    if (fallback == NULL) {
        return false;
    }

    fallback->mode = APP_FALLBACK_IDLE;
    fallback->attempts = 0u;
    return true;
}
