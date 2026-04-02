#include <stddef.h>

#include "app_route.h"

bool app_route_wrapper_validate(const app_route_wrapper_t *wrapper) {
    if (wrapper == NULL || !wrapper->present) {
        return false;
    }

    return wrapper->route.segment_count > 0u &&
           wrapper->route.segment_count <= APP_ROUTE_MAX_SEGMENTS;
}
