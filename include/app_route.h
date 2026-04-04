#ifndef APP_ROUTE_H
#define APP_ROUTE_H

#include <stdbool.h>

#include "app_plan_executor.h"
#include "generated_routes.h"

bool app_route_get(node_id_t from_node, node_id_t to_node, const route_entry_t **entry);
bool app_route_target_node_for_action(const app_plan_action_t *action, node_id_t current_node,
                                      node_id_t *target_node);
bool app_route_color_zone_for_node(node_id_t node_id, uint8_t *color_id);

#endif
