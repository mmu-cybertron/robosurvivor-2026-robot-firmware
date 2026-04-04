#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "app_debug_cli.h"
#include "generated_layouts.h"

static void trim_copy(const char *input, char *output, size_t output_size) {
    size_t start = 0u;
    size_t end = strlen(input);
    size_t write = 0u;

    while (input[start] != '\0' && isspace((unsigned char)input[start])) {
        start += 1u;
    }
    while (end > start && isspace((unsigned char)input[end - 1u])) {
        end -= 1u;
    }

    while (start < end && write + 1u < output_size) {
        output[write++] = (char)tolower((unsigned char)input[start++]);
    }
    output[write] = '\0';
}

bool app_debug_cli_parse_layout_id(const char *text, uint16_t *layout_id) {
    char *end = NULL;
    unsigned long value = 0ul;

    if (text == NULL || layout_id == NULL) {
        return false;
    }

    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || end == text) {
        return false;
    }
    while (*end != '\0') {
        if (!isspace((unsigned char)*end)) {
            return false;
        }
        end += 1;
    }
    if (value >= g_layout_count) {
        return false;
    }

    *layout_id = (uint16_t)value;
    return true;
}

bool app_debug_cli_parse_mode(const char *text, app_plan_mode_t *mode) {
    char normalized[32] = {0};

    if (text == NULL || mode == NULL) {
        return false;
    }

    trim_copy(text, normalized, sizeof(normalized));
    if (strcmp(normalized, "omni") == 0 || strcmp(normalized, "omniscient") == 0) {
        *mode = APP_PLAN_MODE_OMNISCIENT;
        return true;
    }
    if (strcmp(normalized, "bus") == 0 || strcmp(normalized, "bus_route") == 0) {
        *mode = APP_PLAN_MODE_BUS_ROUTE;
        return true;
    }
    if (strcmp(normalized, "bus_live") == 0 || strcmp(normalized, "live") == 0) {
        *mode = APP_PLAN_MODE_BUS_LIVE;
        return true;
    }

    return false;
}

bool app_debug_cli_parse_run_mode(const char *text, app_debug_run_mode_t *run_mode) {
    char normalized[32] = {0};

    if (text == NULL || run_mode == NULL) {
        return false;
    }

    trim_copy(text, normalized, sizeof(normalized));
    if (normalized[0] == '\0' || strcmp(normalized, "step") == 0) {
        *run_mode = APP_DEBUG_RUN_MODE_STEP;
        return true;
    }
    if (strcmp(normalized, "auto") == 0) {
        *run_mode = APP_DEBUG_RUN_MODE_AUTO;
        return true;
    }

    return false;
}
