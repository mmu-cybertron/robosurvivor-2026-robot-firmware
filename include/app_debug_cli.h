#ifndef APP_DEBUG_CLI_H
#define APP_DEBUG_CLI_H

#include <stdbool.h>
#include <stdint.h>

#include "app_plan_executor.h"

typedef enum {
    APP_DEBUG_RUN_MODE_STEP = 0,
    APP_DEBUG_RUN_MODE_AUTO,
} app_debug_run_mode_t;

bool app_debug_cli_parse_layout_id(const char *text, uint16_t *layout_id);
bool app_debug_cli_parse_mode(const char *text, app_plan_mode_t *mode);
bool app_debug_cli_parse_run_mode(const char *text, app_debug_run_mode_t *run_mode);

#endif
