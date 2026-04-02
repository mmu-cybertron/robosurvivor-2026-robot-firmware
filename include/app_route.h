#ifndef APP_ROUTE_H
#define APP_ROUTE_H

#include <stdbool.h>
#include <stdint.h>

#define APP_ROUTE_MAX_SEGMENTS 8u

typedef struct {
    uint8_t segment_count;
    uint8_t segment_ids[APP_ROUTE_MAX_SEGMENTS];
} app_route_t;

typedef struct {
    bool present;
    app_route_t route;
} app_route_wrapper_t;

bool app_route_wrapper_validate(const app_route_wrapper_t *wrapper);

#endif
