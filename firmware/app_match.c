#include <stddef.h>
#include <string.h>

#include "app_match.h"
#include "app_route.h"

/*
 * Build the runner-facing view for the active step by combining:
 * - the decoded high-level action from the selected plan table
 * - the target node for that action
 * - the generated route entry, when movement is required
 */
static bool fill_step_view(app_match_t *match, app_match_step_view_t *step_view) {
    const route_entry_t *route = NULL;

    if (match == NULL || step_view == NULL || match->run_state == APP_MATCH_RUN_FAILED ||
        match->run_state == APP_MATCH_RUN_COMPLETED) {
        return false;
    }

    if (!app_plan_executor_get_action(match->config.plan_mode, match->config.layout_id,
                                      match->state.plan_step_index, &step_view->action)) {
        match->run_state = APP_MATCH_RUN_COMPLETED;
        match->state.completed = true;
        return false;
    }

    step_view->has_route = false;
    memset(&step_view->route, 0, sizeof(step_view->route));
    step_view->target_node = match->state.current_node;

    if (!app_route_target_node_for_action(&step_view->action, match->state.current_node,
                                          &step_view->target_node)) {
        return true;
    }

    if (step_view->target_node != match->state.current_node &&
        app_route_get(match->state.current_node, step_view->target_node, &route)) {
        step_view->has_route = true;
        step_view->route = *route;
    }

    return true;
}

void app_match_init(app_match_t *match) {
    if (match == NULL) {
        return;
    }

    memset(match, 0, sizeof(*match));
    (void)app_match_state_init(&match->state, 0u);
    app_nav_fsm_init(&match->nav);
    app_manipulator_init(&match->manipulator);
    app_fallback_init(&match->fallback);
    match->config.layout_id = 0u;
    match->config.plan_mode = APP_PLAN_MODE_OMNISCIENT;
    match->run_state = APP_MATCH_RUN_IDLE;
}

bool app_match_begin(app_match_t *match) {
    if (match == NULL) {
        return false;
    }

    match->run_state = APP_MATCH_RUN_RUNNING;
    return true;
}

bool app_match_complete(app_match_t *match) {
    if (match == NULL) {
        return false;
    }

    match->run_state = APP_MATCH_RUN_COMPLETED;
    match->state.completed = true;
    return true;
}

bool app_match_start(app_match_t *match, const app_match_config_t *config) {
    if (match == NULL || config == NULL) {
        return false;
    }

    if (!app_match_state_init(&match->state, config->layout_id)) {
        return false;
    }

    match->config = *config;
    app_nav_fsm_init(&match->nav);
    app_manipulator_init(&match->manipulator);
    app_fallback_init(&match->fallback);
    match->run_state = APP_MATCH_RUN_READY;
    return true;
}

bool app_match_get_current_step(app_match_t *match, app_match_step_view_t *step_view) {
    if (match == NULL || step_view == NULL) {
        return false;
    }

    if (match->run_state == APP_MATCH_RUN_READY) {
        match->run_state = APP_MATCH_RUN_RUNNING;
    }

    return fill_step_view(match, step_view);
}

bool app_match_apply_step_success(app_match_t *match) {
    app_match_step_view_t step_view = {0};

    if (!fill_step_view(match, &step_view)) {
        return false;
    }

    /* Re-read the currently active step so state only advances from one source of truth. */
    if (!app_match_state_apply_success(&match->state, &step_view.action, step_view.target_node)) {
        return false;
    }

    if (match->state.completed) {
        match->run_state = APP_MATCH_RUN_COMPLETED;
    }

    return true;
}

bool app_match_mark_failed(app_match_t *match) {
    if (match == NULL) {
        return false;
    }

    match->run_state = APP_MATCH_RUN_FAILED;
    return true;
}
