#ifndef APP_MATCH_H
#define APP_MATCH_H

#include <stdbool.h>
#include <stdint.h>

#include "app_fallback.h"
#include "app_bus_live_policy.h"
#include "app_manipulator.h"
#include "app_match_state.h"
#include "app_nav_fsm.h"
#include "app_plan_executor.h"
#include "generated_routes.h"

/* High-level lifecycle states for one match run. */
typedef enum {
    APP_MATCH_RUN_IDLE = 0,
    APP_MATCH_RUN_READY,
    APP_MATCH_RUN_RUNNING,
    APP_MATCH_RUN_COMPLETED,
    APP_MATCH_RUN_FAILED,
} app_match_run_state_t;

typedef struct {
    uint16_t layout_id;
    app_plan_mode_t plan_mode;
} app_match_config_t;

typedef struct {
    app_plan_action_t action;
    node_id_t target_node;
    bool has_route;
    route_entry_t route;
} app_match_step_view_t;

/* Top-level coordinator state shared by host tests and future firmware flow. */
typedef struct {
    bool pending;
    uint8_t branch_id;
    uint8_t slot_index;
} app_match_pending_pick_reveal_t;

typedef struct {
    app_match_state_t state;
    app_nav_fsm_t nav;
    app_manipulator_t manipulator;
    app_fallback_t fallback;
    app_match_config_t config;
    app_bus_live_knowledge_t bus_live_knowledge;
    app_match_pending_pick_reveal_t pending_pick_reveal;
    app_match_run_state_t run_state;
} app_match_t;

void app_match_init(app_match_t *match);
bool app_match_begin(app_match_t *match);
bool app_match_complete(app_match_t *match);

/* Reset the coordinator for the selected layout and imported policy mode. */
bool app_match_start(app_match_t *match, const app_match_config_t *config);
/* Read the current action plus its resolved target node and route entry. */
bool app_match_get_current_step(app_match_t *match, app_match_step_view_t *step_view);
/* Preview the next step after a successful completion of the current one, if knowable now. */
bool app_match_preview_next_step(const app_match_t *match, app_match_step_view_t *step_view);
/* Find the next future resource slot reachable from the current state without hidden reveals. */
bool app_match_preview_next_resource_slot(const app_match_t *match, uint8_t *slot_index);
/* Advance logical state only after the current step is considered successful. */
bool app_match_apply_step_success(app_match_t *match);
bool app_match_has_pending_pick_reveal(const app_match_t *match);
bool app_match_apply_pick_reveal(app_match_t *match, uint8_t branch_id, uint8_t slot_index,
                                 uint8_t color_id);
bool app_match_mark_failed(app_match_t *match);

#endif
