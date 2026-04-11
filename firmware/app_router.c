#include <float.h>
#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "app_router.h"

typedef enum {
    ROUTER_NODE_START = 0,
    ROUTER_NODE_C_START,
    ROUTER_NODE_J_MAIN,
    ROUTER_NODE_LOOP_BL,
    ROUTER_NODE_LOOP_BR,
    ROUTER_NODE_LOOP_TL,
    ROUTER_NODE_LOOP_TR,
    ROUTER_NODE_TOP_LEFT_CORNER,
    ROUTER_NODE_BOTTOM_LEFT_CORNER,
    ROUTER_NODE_TOP_RIGHT_CORNER,
    ROUTER_NODE_BOTTOM_RIGHT_CORNER,
    ROUTER_NODE_BLACK_ZONE_RIGHT,
    ROUTER_NODE_BLACK_ZONE,
    ROUTER_NODE_LOOP_LEFT_Y,
    ROUTER_NODE_J_MID_LEFT,
    ROUTER_NODE_LOOP_RIGHT_B,
    ROUTER_NODE_LOOP_RIGHT_G,
    ROUTER_NODE_ZONE_YELLOW,
    ROUTER_NODE_ZONE_RED,
    ROUTER_NODE_ZONE_BLUE,
    ROUTER_NODE_ZONE_GREEN,
    ROUTER_NODE_ENTRY_RED,
    ROUTER_NODE_LOCK_RED,
    ROUTER_NODE_R_RED_1,
    ROUTER_NODE_R_RED_2,
    ROUTER_NODE_J_YELLOW,
    ROUTER_NODE_ENTRY_YELLOW,
    ROUTER_NODE_LOCK_YELLOW,
    ROUTER_NODE_R_YELLOW_1,
    ROUTER_NODE_R_YELLOW_2,
    ROUTER_NODE_J_BLUE,
    ROUTER_NODE_ENTRY_BLUE,
    ROUTER_NODE_LOCK_BLUE,
    ROUTER_NODE_R_BLUE_1,
    ROUTER_NODE_R_BLUE_2,
    ROUTER_NODE_J_GREEN,
    ROUTER_NODE_ENTRY_GREEN,
    ROUTER_NODE_LOCK_GREEN,
    ROUTER_NODE_R_GREEN_1,
    ROUTER_NODE_R_GREEN_2,
    ROUTER_NODE_COUNT
} app_router_node_id_t;

typedef enum {
    ROUTER_LINE_SOLID = 0,
    ROUTER_LINE_DASHED,
    ROUTER_LINE_ZIGZAG,
    ROUTER_LINE_SINE,
} app_router_line_type_t;

typedef enum {
    ROUTER_TURN_NONE = 0,
    ROUTER_TURN_LIGHT,
    ROUTER_TURN_HEAVY,
} app_router_turn_cost_t;

typedef struct {
    app_router_node_id_t from;
    app_router_node_id_t to;
    uint16_t distance_mm;
    uint8_t bidirectional;
    uint8_t line_type;
    uint8_t turn_cost_class;
} app_router_edge_t;

typedef struct {
    node_id_t public_node;
    app_router_node_id_t router_node;
} app_router_public_node_map_t;

static const float k_line_speed_mm_s[] = {
    320.0f,
    250.0f,
    220.0f,
    280.0f,
};

static const float k_turn_penalty_s[] = {
    0.0f,
    0.25f,
    0.6f,
};

static const float k_junction_decision_s = 0.2f;

static const char *k_router_node_names[ROUTER_NODE_COUNT] = {
    "START",
    "C_START",
    "J_MAIN",
    "LOOP_BL",
    "LOOP_BR",
    "LOOP_TL",
    "LOOP_TR",
    "TOP_LEFT_CORNER",
    "BOTTOM_LEFT_CORNER",
    "TOP_RIGHT_CORNER",
    "BOTTOM_RIGHT_CORNER",
    "BLACK_ZONE_RIGHT",
    "BLACK_ZONE",
    "LOOP_LEFT_Y",
    "J_MID_LEFT",
    "LOOP_RIGHT_B",
    "LOOP_RIGHT_G",
    "ZONE_YELLOW",
    "ZONE_RED",
    "ZONE_BLUE",
    "ZONE_GREEN",
    "ENTRY_RED",
    "LOCK_RED",
    "R_RED_1",
    "R_RED_2",
    "J_YELLOW",
    "ENTRY_YELLOW",
    "LOCK_YELLOW",
    "R_YELLOW_1",
    "R_YELLOW_2",
    "J_BLUE",
    "ENTRY_BLUE",
    "LOCK_BLUE",
    "R_BLUE_1",
    "R_BLUE_2",
    "J_GREEN",
    "ENTRY_GREEN",
    "LOCK_GREEN",
    "R_GREEN_1",
    "R_GREEN_2",
};

static const app_router_public_node_map_t k_public_nodes[] = {
    {NODE_START, ROUTER_NODE_START},
    {NODE_BLACK_ZONE, ROUTER_NODE_BLACK_ZONE},
    {NODE_BLACK_ZONE_RIGHT, ROUTER_NODE_BLACK_ZONE_RIGHT},
    {NODE_ZONE_RED, ROUTER_NODE_ZONE_RED},
    {NODE_ZONE_YELLOW, ROUTER_NODE_ZONE_YELLOW},
    {NODE_ZONE_BLUE, ROUTER_NODE_ZONE_BLUE},
    {NODE_ZONE_GREEN, ROUTER_NODE_ZONE_GREEN},
    {NODE_LOCK_RED, ROUTER_NODE_LOCK_RED},
    {NODE_LOCK_YELLOW, ROUTER_NODE_LOCK_YELLOW},
    {NODE_LOCK_BLUE, ROUTER_NODE_LOCK_BLUE},
    {NODE_LOCK_GREEN, ROUTER_NODE_LOCK_GREEN},
    {NODE_R_RED_1, ROUTER_NODE_R_RED_1},
    {NODE_R_RED_2, ROUTER_NODE_R_RED_2},
    {NODE_R_YELLOW_1, ROUTER_NODE_R_YELLOW_1},
    {NODE_R_YELLOW_2, ROUTER_NODE_R_YELLOW_2},
    {NODE_R_BLUE_1, ROUTER_NODE_R_BLUE_1},
    {NODE_R_BLUE_2, ROUTER_NODE_R_BLUE_2},
    {NODE_R_GREEN_1, ROUTER_NODE_R_GREEN_1},
    {NODE_R_GREEN_2, ROUTER_NODE_R_GREEN_2},
};

static const app_router_edge_t k_edges[] = {
    {ROUTER_NODE_START, ROUTER_NODE_C_START, 300u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_C_START, ROUTER_NODE_J_MAIN, 250u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_MAIN, ROUTER_NODE_J_YELLOW, 200u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_J_YELLOW, ROUTER_NODE_J_BLUE, 200u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_J_BLUE, ROUTER_NODE_J_GREEN, 200u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_J_MAIN, ROUTER_NODE_J_MID_LEFT, 200u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_MID_LEFT, ROUTER_NODE_LOOP_BL, 450u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_MID_LEFT, ROUTER_NODE_LOOP_BR, 850u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_LEFT_Y, ROUTER_NODE_LOOP_TL, 420u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_LOOP_LEFT_Y, ROUTER_NODE_LOOP_BL, 550u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_RIGHT_G, ROUTER_NODE_LOOP_RIGHT_B, 120u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_LOOP_BR, ROUTER_NODE_LOOP_RIGHT_G, 260u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_RIGHT_B, ROUTER_NODE_LOOP_TR, 420u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_LOOP_TL, ROUTER_NODE_BLACK_ZONE, 450u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_TR, ROUTER_NODE_BLACK_ZONE_RIGHT, 500u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_LIGHT},
    {ROUTER_NODE_BLACK_ZONE, ROUTER_NODE_TOP_LEFT_CORNER, 100u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_BLACK_ZONE, ROUTER_NODE_BOTTOM_LEFT_CORNER, 100u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_BLACK_ZONE_RIGHT, ROUTER_NODE_TOP_RIGHT_CORNER, 100u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_BLACK_ZONE_RIGHT, ROUTER_NODE_BOTTOM_RIGHT_CORNER, 100u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_TOP_LEFT_CORNER, ROUTER_NODE_TOP_RIGHT_CORNER, 350u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_BOTTOM_LEFT_CORNER, ROUTER_NODE_BOTTOM_RIGHT_CORNER, 350u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_J_MID_LEFT, ROUTER_NODE_ZONE_RED, 250u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_LEFT_Y, ROUTER_NODE_ZONE_YELLOW, 440u, 1u, ROUTER_LINE_ZIGZAG,
     ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_RIGHT_B, ROUTER_NODE_ZONE_BLUE, 440u, 1u, ROUTER_LINE_SINE,
     ROUTER_TURN_LIGHT},
    {ROUTER_NODE_LOOP_RIGHT_G, ROUTER_NODE_ZONE_GREEN, 440u, 1u, ROUTER_LINE_DASHED,
     ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_MAIN, ROUTER_NODE_ENTRY_RED, 180u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_YELLOW, ROUTER_NODE_ENTRY_YELLOW, 180u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_BLUE, ROUTER_NODE_ENTRY_BLUE, 180u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_J_GREEN, ROUTER_NODE_ENTRY_GREEN, 180u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_LIGHT},
    {ROUTER_NODE_ENTRY_RED, ROUTER_NODE_LOCK_RED, 20u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_HEAVY},
    {ROUTER_NODE_LOCK_RED, ROUTER_NODE_R_RED_1, 70u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_LOCK_RED, ROUTER_NODE_R_RED_2, 115u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_ENTRY_YELLOW, ROUTER_NODE_LOCK_YELLOW, 20u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_HEAVY},
    {ROUTER_NODE_LOCK_YELLOW, ROUTER_NODE_R_YELLOW_1, 70u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_LOCK_YELLOW, ROUTER_NODE_R_YELLOW_2, 115u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_NONE},
    {ROUTER_NODE_ENTRY_BLUE, ROUTER_NODE_LOCK_BLUE, 20u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_HEAVY},
    {ROUTER_NODE_LOCK_BLUE, ROUTER_NODE_R_BLUE_1, 70u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_LOCK_BLUE, ROUTER_NODE_R_BLUE_2, 115u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_ENTRY_GREEN, ROUTER_NODE_LOCK_GREEN, 20u, 1u, ROUTER_LINE_SOLID,
     ROUTER_TURN_HEAVY},
    {ROUTER_NODE_LOCK_GREEN, ROUTER_NODE_R_GREEN_1, 70u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
    {ROUTER_NODE_LOCK_GREEN, ROUTER_NODE_R_GREEN_2, 115u, 1u, ROUTER_LINE_SOLID, ROUTER_TURN_NONE},
};

static float edge_cost_s(const app_router_edge_t *edge) {
    return ((float)edge->distance_mm / k_line_speed_mm_s[edge->line_type]) +
           k_turn_penalty_s[edge->turn_cost_class] + k_junction_decision_s;
}

static bool public_to_router(node_id_t public_node, app_router_node_id_t *router_node) {
    size_t i = 0u;

    if (router_node == NULL || public_node >= NODE_ID_T_COUNT) {
        return false;
    }

    for (i = 0u; i < (sizeof(k_public_nodes) / sizeof(k_public_nodes[0])); ++i) {
        if (k_public_nodes[i].public_node == public_node) {
            *router_node = k_public_nodes[i].router_node;
            return true;
        }
    }

    return false;
}

static bool dijkstra_cost(app_router_node_id_t source, app_router_node_id_t target, float *cost_s) {
    float dist[ROUTER_NODE_COUNT];
    bool visited[ROUTER_NODE_COUNT] = {false};
    size_t i = 0u;

    if (cost_s == NULL) {
        return false;
    }

    for (i = 0u; i < ROUTER_NODE_COUNT; ++i) {
        dist[i] = FLT_MAX;
    }
    dist[source] = 0.0f;

    while (true) {
        app_router_node_id_t best_node = ROUTER_NODE_COUNT;
        float best_dist = FLT_MAX;
        size_t edge_index = 0u;

        for (i = 0u; i < ROUTER_NODE_COUNT; ++i) {
            if (!visited[i] && dist[i] < best_dist) {
                best_dist = dist[i];
                best_node = (app_router_node_id_t)i;
            }
        }

        if (best_node == ROUTER_NODE_COUNT) {
            break;
        }
        if (best_node == target) {
            *cost_s = dist[target];
            return true;
        }

        visited[best_node] = true;

        for (edge_index = 0u; edge_index < (sizeof(k_edges) / sizeof(k_edges[0])); ++edge_index) {
            const app_router_edge_t *edge = &k_edges[edge_index];
            app_router_node_id_t neighbor = ROUTER_NODE_COUNT;

            if (edge->from == best_node) {
                neighbor = edge->to;
            } else if (edge->bidirectional != 0u && edge->to == best_node) {
                neighbor = edge->from;
            } else {
                continue;
            }

            if (!visited[neighbor] && dist[best_node] + edge_cost_s(edge) < dist[neighbor]) {
                dist[neighbor] = dist[best_node] + edge_cost_s(edge);
            }
        }
    }

    return false;
}

static bool dijkstra_distance_mm(app_router_node_id_t source, app_router_node_id_t target,
                                 uint16_t *distance_mm) {
    uint32_t dist[ROUTER_NODE_COUNT];
    bool visited[ROUTER_NODE_COUNT] = {false};
    size_t i = 0u;

    if (distance_mm == NULL) {
        return false;
    }

    for (i = 0u; i < ROUTER_NODE_COUNT; ++i) {
        dist[i] = UINT32_MAX;
    }
    dist[source] = 0u;

    while (true) {
        app_router_node_id_t best_node = ROUTER_NODE_COUNT;
        uint32_t best_dist = UINT32_MAX;
        size_t edge_index = 0u;

        for (i = 0u; i < ROUTER_NODE_COUNT; ++i) {
            if (!visited[i] && dist[i] < best_dist) {
                best_dist = dist[i];
                best_node = (app_router_node_id_t)i;
            }
        }

        if (best_node == ROUTER_NODE_COUNT) {
            break;
        }
        if (best_node == target) {
            *distance_mm = (uint16_t)dist[target];
            return true;
        }

        visited[best_node] = true;

        for (edge_index = 0u; edge_index < (sizeof(k_edges) / sizeof(k_edges[0])); ++edge_index) {
            const app_router_edge_t *edge = &k_edges[edge_index];
            app_router_node_id_t neighbor = ROUTER_NODE_COUNT;

            if (edge->from == best_node) {
                neighbor = edge->to;
            } else if (edge->bidirectional != 0u && edge->to == best_node) {
                neighbor = edge->from;
            } else {
                continue;
            }

            if (!visited[neighbor] && dist[best_node] != UINT32_MAX &&
                dist[best_node] + edge->distance_mm < dist[neighbor]) {
                dist[neighbor] = dist[best_node] + edge->distance_mm;
            }
        }
    }

    return false;
}

static bool dijkstra_distance_trace(app_router_node_id_t source, app_router_node_id_t target,
                                    uint16_t *distance_mm, app_router_node_id_t *prev_nodes,
                                    int16_t *prev_edge_indices) {
    uint32_t dist[ROUTER_NODE_COUNT];
    bool visited[ROUTER_NODE_COUNT] = {false};
    size_t i = 0u;

    if (distance_mm == NULL || prev_nodes == NULL || prev_edge_indices == NULL) {
        return false;
    }

    for (i = 0u; i < ROUTER_NODE_COUNT; ++i) {
        dist[i] = UINT32_MAX;
        prev_nodes[i] = ROUTER_NODE_COUNT;
        prev_edge_indices[i] = -1;
    }
    dist[source] = 0u;

    while (true) {
        app_router_node_id_t best_node = ROUTER_NODE_COUNT;
        uint32_t best_dist = UINT32_MAX;
        size_t edge_index = 0u;

        for (i = 0u; i < ROUTER_NODE_COUNT; ++i) {
            if (!visited[i] && dist[i] < best_dist) {
                best_dist = dist[i];
                best_node = (app_router_node_id_t)i;
            }
        }

        if (best_node == ROUTER_NODE_COUNT) {
            break;
        }
        if (best_node == target) {
            *distance_mm = (uint16_t)dist[target];
            return true;
        }

        visited[best_node] = true;

        for (edge_index = 0u; edge_index < (sizeof(k_edges) / sizeof(k_edges[0])); ++edge_index) {
            const app_router_edge_t *edge = &k_edges[edge_index];
            app_router_node_id_t neighbor = ROUTER_NODE_COUNT;

            if (edge->from == best_node) {
                neighbor = edge->to;
            } else if (edge->bidirectional != 0u && edge->to == best_node) {
                neighbor = edge->from;
            } else {
                continue;
            }

            if (!visited[neighbor] && dist[best_node] != UINT32_MAX &&
                dist[best_node] + edge->distance_mm < dist[neighbor]) {
                dist[neighbor] = dist[best_node] + edge->distance_mm;
                prev_nodes[neighbor] = best_node;
                prev_edge_indices[neighbor] = (int16_t)edge_index;
            }
        }
    }

    return false;
}

bool app_router_distance_mm_get(node_id_t from_node, node_id_t to_node, uint16_t *distance_mm) {
    app_router_node_id_t from_router = ROUTER_NODE_COUNT;
    app_router_node_id_t to_router = ROUTER_NODE_COUNT;

    if (distance_mm == NULL) {
        return false;
    }
    if (from_node == to_node) {
        *distance_mm = 0u;
        return true;
    }
    if (!public_to_router(from_node, &from_router) || !public_to_router(to_node, &to_router)) {
        return false;
    }

    return dijkstra_distance_mm(from_router, to_router, distance_mm);
}

bool app_router_distance_segments_format(node_id_t from_node, node_id_t to_node, char *buffer,
                                         size_t buffer_size) {
    app_router_node_id_t from_router = ROUTER_NODE_COUNT;
    app_router_node_id_t to_router = ROUTER_NODE_COUNT;
    app_router_node_id_t prev_nodes[ROUTER_NODE_COUNT];
    int16_t prev_edge_indices[ROUTER_NODE_COUNT];
    app_router_node_id_t reverse_nodes[ROUTER_NODE_COUNT];
    uint16_t distance_mm = 0u;
    size_t reverse_node_count = 0u;
    size_t used = 0u;
    app_router_node_id_t node = ROUTER_NODE_COUNT;

    if (buffer == NULL || buffer_size == 0u) {
        return false;
    }
    if (!public_to_router(from_node, &from_router) || !public_to_router(to_node, &to_router)) {
        return false;
    }

    buffer[0] = '\0';
    if (from_router == to_router) {
        return snprintf(buffer, buffer_size, "%s (0 mm)", k_router_node_names[from_router]) > 0;
    }
    if (!dijkstra_distance_trace(from_router, to_router, &distance_mm, prev_nodes,
                                 prev_edge_indices)) {
        return false;
    }

    node = to_router;
    while (true) {
        if (reverse_node_count >= ROUTER_NODE_COUNT) {
            return false;
        }
        reverse_nodes[reverse_node_count++] = node;
        if (node == from_router) {
            break;
        }
        if (prev_edge_indices[node] < 0 || prev_nodes[node] == ROUTER_NODE_COUNT) {
            return false;
        }
        node = prev_nodes[node];
    }

    for (size_t i = reverse_node_count; i-- > 1u;) {
        const app_router_node_id_t segment_from = reverse_nodes[i];
        const app_router_node_id_t segment_to = reverse_nodes[i - 1u];
        const app_router_edge_t *edge = &k_edges[prev_edge_indices[segment_to]];
        const int written = snprintf(buffer + used, buffer_size - used, "%s%s -> %s: %u mm",
                                     used == 0u ? "" : " | ",
                                     k_router_node_names[segment_from],
                                     k_router_node_names[segment_to],
                                     (unsigned)edge->distance_mm);

        if (written < 0 || (size_t)written >= buffer_size - used) {
            return false;
        }
        used += (size_t)written;
    }

    return true;
}

bool app_router_cost_get(node_id_t from_node, node_id_t to_node, float *cost_s) {
    app_router_node_id_t from_router = ROUTER_NODE_COUNT;
    app_router_node_id_t to_router = ROUTER_NODE_COUNT;

    if (cost_s == NULL) {
        return false;
    }
    if (from_node == to_node) {
        *cost_s = 0.0f;
        return true;
    }
    if (!public_to_router(from_node, &from_router) || !public_to_router(to_node, &to_router)) {
        return false;
    }

    return dijkstra_cost(from_router, to_router, cost_s);
}

bool app_router_nearest_black_zone(node_id_t from_node, node_id_t *target_node) {
    float left_cost = 0.0f;
    float right_cost = 0.0f;
    bool has_left = false;
    bool has_right = false;

    if (target_node == NULL) {
        return false;
    }

    has_left = app_router_cost_get(from_node, NODE_BLACK_ZONE, &left_cost);
    has_right = app_router_cost_get(from_node, NODE_BLACK_ZONE_RIGHT, &right_cost);
    if (!has_left && !has_right) {
        return false;
    }
    if (!has_left) {
        *target_node = NODE_BLACK_ZONE_RIGHT;
        return true;
    }
    if (!has_right || left_cost <= right_cost) {
        *target_node = NODE_BLACK_ZONE;
        return true;
    }

    *target_node = NODE_BLACK_ZONE_RIGHT;
    return true;
}
