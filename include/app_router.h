#ifndef APP_ROUTER_H
#define APP_ROUTER_H

#include <stdbool.h>

#include "generated_routes.h"

bool app_router_cost_get(node_id_t from_node, node_id_t to_node, float *cost_s);
bool app_router_nearest_black_zone(node_id_t from_node, node_id_t *target_node);

#endif
