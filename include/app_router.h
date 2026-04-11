#ifndef APP_ROUTER_H
#define APP_ROUTER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "generated_routes.h"

bool app_router_distance_mm_get(node_id_t from_node, node_id_t to_node, uint16_t *distance_mm);
bool app_router_distance_segments_format(node_id_t from_node, node_id_t to_node, char *buffer,
                                         size_t buffer_size);
bool app_router_cost_get(node_id_t from_node, node_id_t to_node, float *cost_s);
bool app_router_nearest_black_zone(node_id_t from_node, node_id_t *target_node);

#endif
