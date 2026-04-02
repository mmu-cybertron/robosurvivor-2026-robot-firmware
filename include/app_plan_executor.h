#ifndef APP_PLAN_EXECUTOR_H
#define APP_PLAN_EXECUTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    APP_PLAN_OP_INVALID = 0,
    APP_PLAN_OP_ROUTE = 1,
    APP_PLAN_OP_MANIPULATE = 2,
    APP_PLAN_OP_WAIT = 3,
} app_plan_opcode_t;

typedef struct {
    app_plan_opcode_t opcode;
    uint8_t arg0;
    uint8_t arg1;
} app_plan_step_t;

#define APP_PLAN_MAX_STEPS 8u

typedef struct {
    app_plan_step_t steps[APP_PLAN_MAX_STEPS];
    size_t step_count;
} app_plan_t;

bool app_plan_executor_decode(const uint8_t *payload, size_t payload_len, app_plan_t *plan);

#endif
