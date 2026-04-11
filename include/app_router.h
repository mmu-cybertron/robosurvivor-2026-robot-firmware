#ifndef APP_ROUTER_H
#define APP_ROUTER_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#include "generated_routes.h"

typedef enum {
    APP_ROUTER_NODE_START = 0,
    APP_ROUTER_NODE_C_START,
    APP_ROUTER_NODE_J_MAIN,
    APP_ROUTER_NODE_LOOP_BL,
    APP_ROUTER_NODE_LOOP_BR,
    APP_ROUTER_NODE_LOOP_TL,
    APP_ROUTER_NODE_LOOP_TR,
    APP_ROUTER_NODE_TOP_LEFT_CORNER,
    APP_ROUTER_NODE_BOTTOM_LEFT_CORNER,
    APP_ROUTER_NODE_TOP_RIGHT_CORNER,
    APP_ROUTER_NODE_BOTTOM_RIGHT_CORNER,
    APP_ROUTER_NODE_BLACK_ZONE_RIGHT,
    APP_ROUTER_NODE_BLACK_ZONE,
    APP_ROUTER_NODE_LOOP_LEFT_Y,
    APP_ROUTER_NODE_J_MID_LEFT,
    APP_ROUTER_NODE_LOOP_RIGHT_B,
    APP_ROUTER_NODE_LOOP_RIGHT_G,
    APP_ROUTER_NODE_ZONE_YELLOW,
    APP_ROUTER_NODE_ZONE_RED,
    APP_ROUTER_NODE_ZONE_BLUE,
    APP_ROUTER_NODE_ZONE_GREEN,
    APP_ROUTER_NODE_ENTRY_RED,
    APP_ROUTER_NODE_LOCK_RED,
    APP_ROUTER_NODE_R_RED_1,
    APP_ROUTER_NODE_R_RED_2,
    APP_ROUTER_NODE_J_YELLOW,
    APP_ROUTER_NODE_ENTRY_YELLOW,
    APP_ROUTER_NODE_LOCK_YELLOW,
    APP_ROUTER_NODE_R_YELLOW_1,
    APP_ROUTER_NODE_R_YELLOW_2,
    APP_ROUTER_NODE_J_BLUE,
    APP_ROUTER_NODE_ENTRY_BLUE,
    APP_ROUTER_NODE_LOCK_BLUE,
    APP_ROUTER_NODE_R_BLUE_1,
    APP_ROUTER_NODE_R_BLUE_2,
    APP_ROUTER_NODE_J_GREEN,
    APP_ROUTER_NODE_ENTRY_GREEN,
    APP_ROUTER_NODE_LOCK_GREEN,
    APP_ROUTER_NODE_R_GREEN_1,
    APP_ROUTER_NODE_R_GREEN_2,
    APP_ROUTER_NODE_COUNT
} app_router_node_t;

bool app_router_section_id_get(app_router_node_t from_node, app_router_node_t to_node,
                               uint16_t *section_id);
bool app_router_node_path_format(node_id_t from_node, node_id_t to_node, char *buffer,
                                 size_t buffer_size);
bool app_router_section_ids_format(node_id_t from_node, node_id_t to_node, char *buffer,
                                   size_t buffer_size);
bool app_router_cost_get(node_id_t from_node, node_id_t to_node, float *cost_s);
bool app_router_nearest_black_zone(node_id_t from_node, node_id_t *target_node);

#endif
