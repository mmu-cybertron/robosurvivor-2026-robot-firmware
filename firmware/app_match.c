#include <stddef.h>
#include <string.h>

#include "app_match.h"
#include "app_route.h"

static void clear_pending_pick_reveal(app_match_t *match) {
    match->pending_pick_reveal.pending = false;
    match->pending_pick_reveal.branch_id = 0u;
    match->pending_pick_reveal.slot_index = 0u;
}

static void update_bus_live_runtime_after_success(app_match_t *match,
                                                  const app_plan_action_t *action) {
    if (match->config.plan_mode != APP_PLAN_MODE_BUS_LIVE || action == NULL) {
        return;
    }

    match->bus_live_knowledge.should_finish_cheap_remaining_cargo = false;
    match->bus_live_knowledge.cheap_remaining_cargo_color = COLOR_ID_T_COUNT;

    if (action->type == ACT_DROP_RESOURCE && match->state.inventory_count == 1u) {
        const uint8_t remaining_color = match->state.inventory_items[0].color_id;

        if (remaining_color < COLOR_ID_T_COUNT) {
            match->bus_live_knowledge.should_finish_cheap_remaining_cargo = true;
            match->bus_live_knowledge.cheap_remaining_cargo_color = remaining_color;
        }
    }
}

static bool fill_step_view(app_match_t *match, app_match_step_view_t *step_view) {
    const route_entry_t *route = NULL;

    if (match == NULL || step_view == NULL || match->run_state == APP_MATCH_RUN_FAILED ||
        match->run_state == APP_MATCH_RUN_COMPLETED) {
        return false;
    }

    if (match->pending_pick_reveal.pending) {
        return false;
    }

    if (!app_plan_executor_get_action_for_state(match->config.plan_mode, &match->state,
                                                &match->bus_live_knowledge, &step_view->action)) {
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
    app_bus_live_knowledge_init(&match->bus_live_knowledge);
    clear_pending_pick_reveal(match);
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
    app_bus_live_knowledge_init(&match->bus_live_knowledge);
    clear_pending_pick_reveal(match);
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

bool app_match_preview_next_step(const app_match_t *match, app_match_step_view_t *step_view) {
    app_match_t preview_match = {0};

    if (match == NULL || step_view == NULL) {
        return false;
    }

    preview_match = *match;
    if (!app_match_apply_step_success(&preview_match)) {
        return false;
    }

    if (preview_match.pending_pick_reveal.pending) {
        return false;
    }

    return app_match_get_current_step(&preview_match, step_view);
}

bool app_match_preview_next_resource_slot(const app_match_t *match, uint8_t *slot_index) {
    app_match_t preview_match = {0};
    app_match_step_view_t step_view = {0};

    if (match == NULL || slot_index == NULL) {
        return false;
    }

    preview_match = *match;
    if (!app_match_apply_step_success(&preview_match) ||
        preview_match.pending_pick_reveal.pending) {
        return false;
    }

    while (app_match_get_current_step(&preview_match, &step_view)) {
        if (step_view.action.type == ACT_PICK_RESOURCE) {
            *slot_index = step_view.action.slot_index;
            return true;
        }

        if (!app_match_apply_step_success(&preview_match) ||
            preview_match.pending_pick_reveal.pending) {
            return false;
        }
    }

    return false;
}

bool app_match_apply_step_success(app_match_t *match) {
    app_match_step_view_t step_view = {0};

    if (match == NULL || match->pending_pick_reveal.pending || !fill_step_view(match, &step_view)) {
        return false;
    }

    if (match->config.plan_mode == APP_PLAN_MODE_BUS_LIVE &&
        step_view.action.type == ACT_PICK_RESOURCE) {
        if (!app_match_state_apply_pick_resource_start(&match->state, &step_view.action,
                                                       step_view.target_node)) {
            return false;
        }
        match->pending_pick_reveal.pending = true;
        match->pending_pick_reveal.branch_id = step_view.action.branch_id;
        match->pending_pick_reveal.slot_index = step_view.action.slot_index;
    } else {
        if (!app_match_state_apply_success(&match->state, &step_view.action,
                                           step_view.target_node)) {
            return false;
        }
        update_bus_live_runtime_after_success(match, &step_view.action);
    }

    if (match->state.completed) {
        match->run_state = APP_MATCH_RUN_COMPLETED;
    }

    return true;
}

bool app_match_has_pending_pick_reveal(const app_match_t *match) {
    return match != NULL && match->pending_pick_reveal.pending;
}

bool app_match_apply_pick_reveal(app_match_t *match, uint8_t branch_id, uint8_t slot_index,
                                 uint8_t color_id) {
    if (match == NULL || match->config.plan_mode != APP_PLAN_MODE_BUS_LIVE ||
        !match->pending_pick_reveal.pending || match->pending_pick_reveal.branch_id != branch_id ||
        match->pending_pick_reveal.slot_index != slot_index || color_id >= COLOR_ID_T_COUNT) {
        return false;
    }
    if (!app_match_state_apply_pick_reveal(&match->state, branch_id, slot_index, color_id)) {
        return false;
    }

    match->bus_live_knowledge.known_slots[branch_id][slot_index] =
        (app_policy_known_color_t)color_id;
    match->bus_live_knowledge.should_finish_cheap_remaining_cargo = false;
    match->bus_live_knowledge.cheap_remaining_cargo_color = COLOR_ID_T_COUNT;
    clear_pending_pick_reveal(match);
    return true;
}

bool app_match_mark_failed(app_match_t *match) {
    if (match == NULL) {
        return false;
    }

    match->run_state = APP_MATCH_RUN_FAILED;
    return true;
}
