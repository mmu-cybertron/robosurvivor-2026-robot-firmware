#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "app_debug_cli.h"
#include "app_debug_format.h"
#include "app_match.h"
#include "app_router.h"
#include "generated_layouts.h"

static int prompt_line(const char *label, char *buffer, size_t buffer_size) {
    if (label == NULL || buffer == NULL || buffer_size == 0u) {
        return 0;
    }

    printf("%s", label);
    fflush(stdout);
    if (fgets(buffer, (int)buffer_size, stdin) == NULL) {
        return 0;
    }
    return 1;
}

static void print_step(const app_match_t *match, const app_match_step_view_t *step_view) {
    char action_buffer[128] = {0};
    char pick_color_buffer[64] = {0};
    char route_buffer[256] = {0};
    char state_buffer[256] = {0};
    char knowledge_buffer[256] = {0};
    app_match_step_view_t next_step = {0};
    const char *next_slot_label = "<unknown>";
    const char *distance_label = "<unknown>";
    const char *next_distance_label = "<unknown>";
    const char *segments_label = "<unknown>";
    const char *next_segments_label = "<unknown>";
    char next_slot_buffer[16] = {0};
    char distance_buffer[32] = {0};
    char next_distance_buffer[32] = {0};
    char segments_buffer[768] = {0};
    char next_segments_buffer[768] = {0};
    uint8_t next_slot_index = 0u;
    uint16_t distance_mm = 0u;
    uint16_t next_distance_mm = 0u;

    (void)app_debug_format_action(&step_view->action, action_buffer, sizeof(action_buffer));
    (void)app_debug_format_state(&match->state, state_buffer, sizeof(state_buffer));
    if (app_match_preview_next_resource_slot(match, &next_slot_index)) {
        (void)snprintf(next_slot_buffer, sizeof(next_slot_buffer), "%u",
                       (unsigned)next_slot_index);
        next_slot_label = next_slot_buffer;
    }

    printf("\nStep %u\n", (unsigned)match->state.plan_step_index);
    printf("Mode: %s  Layout: %u\n", app_debug_format_mode_name(match->config.plan_mode),
           (unsigned)match->config.layout_id);
    printf("Action: %s\n", action_buffer);
    if (app_debug_format_pick_color(&step_view->action, pick_color_buffer,
                                    sizeof(pick_color_buffer))) {
        printf("Pick Colour: %s\n", pick_color_buffer);
    }
    printf("Target: %s\n", app_debug_format_node_name(step_view->target_node));
    if (step_view->has_route &&
        app_router_distance_mm_get(match->state.current_node, step_view->target_node,
                                   &distance_mm)) {
        (void)snprintf(distance_buffer, sizeof(distance_buffer), "%u mm", (unsigned)distance_mm);
        distance_label = distance_buffer;
        if (app_router_distance_segments_format(match->state.current_node, step_view->target_node,
                                                segments_buffer, sizeof(segments_buffer))) {
            segments_label = segments_buffer;
        }
    }
    if (app_match_preview_next_step(match, &next_step) &&
        app_router_distance_mm_get(step_view->target_node, next_step.target_node,
                                   &next_distance_mm)) {
        (void)snprintf(next_distance_buffer, sizeof(next_distance_buffer), "%u mm",
                       (unsigned)next_distance_mm);
        next_distance_label = next_distance_buffer;
        if (app_router_distance_segments_format(step_view->target_node, next_step.target_node,
                                                next_segments_buffer,
                                                sizeof(next_segments_buffer))) {
            next_segments_label = next_segments_buffer;
        }
    }
    printf("Distance: %s\n", distance_label);
    printf("Segments: %s\n", segments_label);
    printf("Next Distance: %s\n", next_distance_label);
    printf("Next Segments: %s\n", next_segments_label);
    printf("Slot: %d\n", atoi(strrchr(app_debug_format_node_name(step_view->target_node), '_') + 1));
    printf("Next Slot: %s\n", next_slot_label);
    if (step_view->has_route &&
        app_debug_format_route_steps(&step_view->route, route_buffer, sizeof(route_buffer))) {
        printf("Route: %s\n", route_buffer);
    } else {
        printf("Route: <none>\n");
    }
    printf("State: %s\n", state_buffer);
    if (match->config.plan_mode == APP_PLAN_MODE_BUS_LIVE &&
        app_debug_format_known_slots(&match->bus_live_knowledge, knowledge_buffer,
                                     sizeof(knowledge_buffer))) {
        printf("Knowledge: %s\n", knowledge_buffer);
    }
}

static int inject_pick_reveal(app_match_t *match) {
    const uint8_t branch_id = match->pending_pick_reveal.branch_id;
    const uint8_t slot_index = match->pending_pick_reveal.slot_index;
    const uint8_t color_id = g_layouts[match->config.layout_id].slots[branch_id][slot_index];

    if (!app_match_has_pending_pick_reveal(match) || color_id >= COLOR_ID_T_COUNT ||
        !app_match_apply_pick_reveal(match, branch_id, slot_index, color_id)) {
        puts("Could not apply pickup reveal.");
        return 0;
    }

    printf("Reveal: branch=%s slot=%u color=%s\n",
           branch_id == BRANCH_RED      ? "RED"
           : branch_id == BRANCH_YELLOW ? "YELLOW"
           : branch_id == BRANCH_BLUE   ? "BLUE"
                                        : "GREEN",
           (unsigned)(slot_index + 1u),
           color_id == COLOR_RED      ? "RED"
           : color_id == COLOR_YELLOW ? "YELLOW"
           : color_id == COLOR_BLUE   ? "BLUE"
                                      : "GREEN");
    return 1;
}

static int run_auto_trace(app_match_t *match) {
    app_match_step_view_t step_view = {0};
    char trace_buffer[512] = {0};
    char summary_buffer[256] = {0};
    char knowledge_buffer[256] = {0};

    while (app_match_get_current_step(match, &step_view)) {
        if (!app_debug_format_trace_line(match->state.plan_step_index, &step_view.action,
                                         step_view.target_node, &match->state, trace_buffer,
                                         sizeof(trace_buffer))) {
            puts("Could not format trace line.");
            return 1;
        }
        puts(trace_buffer);
        if (!app_match_apply_step_success(match)) {
            if (app_debug_format_final_summary(&match->state, summary_buffer,
                                               sizeof(summary_buffer))) {
                printf("Auto-run failed. %s\n", summary_buffer);
            }
            return 1;
        }
        if (app_match_has_pending_pick_reveal(match)) {
            if (!inject_pick_reveal(match)) {
                return 1;
            }
            if (app_debug_format_known_slots(&match->bus_live_knowledge, knowledge_buffer,
                                             sizeof(knowledge_buffer))) {
                printf("Knowledge: %s\n", knowledge_buffer);
            }
        }
    }

    if (app_debug_format_final_summary(&match->state, summary_buffer, sizeof(summary_buffer))) {
        puts(summary_buffer);
    }
    return match->run_state == APP_MATCH_RUN_COMPLETED ? 0 : 1;
}

int main(void) {
    app_match_t match = {0};
    app_match_step_view_t step_view = {0};
    app_match_config_t config = {0};
    app_debug_run_mode_t run_mode = APP_DEBUG_RUN_MODE_STEP;
    char input[64] = {0};

    app_match_init(&match);

    while (!app_debug_cli_parse_layout_id(input, &config.layout_id)) {
        if (!prompt_line("Layout ID: ", input, sizeof(input))) {
            return 1;
        }
        if (!app_debug_cli_parse_layout_id(input, &config.layout_id)) {
            puts("Invalid layout id. Enter a number between 0 and 575.");
        }
    }

    input[0] = '\0';
    while (!app_debug_cli_parse_mode(input, &config.plan_mode)) {
        if (!prompt_line("Mode (bus|bus_live|omni): ", input, sizeof(input))) {
            return 1;
        }
        if (!app_debug_cli_parse_mode(input, &config.plan_mode)) {
            puts("Invalid mode. Enter 'bus', 'bus_live', or 'omni'.");
        }
    }

    for (;;) {
        if (!prompt_line("Run mode (step|auto) [step]: ", input, sizeof(input))) {
            return 1;
        }
        if (app_debug_cli_parse_run_mode(input, &run_mode)) {
            break;
        }
        puts("Invalid run mode. Enter 'step' or 'auto'.");
    }

    if (!app_match_start(&match, &config)) {
        puts("Failed to start match.");
        return 1;
    }

    if (run_mode == APP_DEBUG_RUN_MODE_AUTO) {
        return run_auto_trace(&match);
    }

    while (app_match_get_current_step(&match, &step_view)) {
        print_step(&match, &step_view);
        if (!prompt_line("Command [s=success, f=fail, q=quit]: ", input, sizeof(input))) {
            return 1;
        }

        if (input[0] == 's' || input[0] == 'S') {
            if (!app_match_apply_step_success(&match)) {
                puts("Could not apply step success.");
                return 1;
            }
            if (app_match_has_pending_pick_reveal(&match) && !inject_pick_reveal(&match)) {
                return 1;
            }
            continue;
        }
        if (input[0] == 'f' || input[0] == 'F') {
            char state_buffer[256] = {0};
            (void)app_match_mark_failed(&match);
            (void)app_debug_format_state(&match.state, state_buffer, sizeof(state_buffer));
            printf("Step failed. %s\n", state_buffer);
            return 1;
        }
        if (input[0] == 'q' || input[0] == 'Q') {
            char state_buffer[256] = {0};
            (void)app_debug_format_state(&match.state, state_buffer, sizeof(state_buffer));
            printf("Quit. %s\n", state_buffer);
            return 0;
        }

        puts("Unknown command. Use s, f, or q.");
    }

    puts("\nPlan finished.");
    return match.run_state == APP_MATCH_RUN_COMPLETED ? 0 : 1;
}
