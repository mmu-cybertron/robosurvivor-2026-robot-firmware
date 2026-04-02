#include "app_plan_executor.h"

static bool is_valid_opcode(uint8_t opcode_value) {
    return opcode_value == (uint8_t)APP_PLAN_OP_ROUTE ||
           opcode_value == (uint8_t)APP_PLAN_OP_MANIPULATE ||
           opcode_value == (uint8_t)APP_PLAN_OP_WAIT;
}

bool app_plan_executor_decode(const uint8_t *payload, size_t payload_len, app_plan_t *plan) {
    if (payload == NULL || plan == NULL || payload_len == 0u) {
        return false;
    }

    const size_t step_count = payload[0];
    const size_t expected_len = 1u + (step_count * 3u);

    if (step_count > APP_PLAN_MAX_STEPS || payload_len != expected_len) {
        return false;
    }

    plan->step_count = step_count;

    for (size_t i = 0; i < step_count; ++i) {
        const size_t offset = 1u + (i * 3u);
        const uint8_t opcode_value = payload[offset];

        if (!is_valid_opcode(opcode_value)) {
            plan->step_count = 0u;
            return false;
        }

        plan->steps[i].opcode = (app_plan_opcode_t)opcode_value;
        plan->steps[i].arg0 = payload[offset + 1u];
        plan->steps[i].arg1 = payload[offset + 2u];
    }

    return true;
}
