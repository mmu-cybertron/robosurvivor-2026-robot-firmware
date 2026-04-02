#include "app_plan_executor.h"
#include "host_test.h"

void
test_plan_executor_decodes_steps(void)
{
    const uint8_t payload[] = {2u,
                               (uint8_t)APP_PLAN_OP_ROUTE,
                               4u,
                               7u,
                               (uint8_t)APP_PLAN_OP_MANIPULATE,
                               9u,
                               1u};
    app_plan_t plan = {0};

    TEST_ASSERT(app_plan_executor_decode(payload, sizeof(payload), &plan));
    TEST_ASSERT_EQ(2, plan.step_count);
    TEST_ASSERT_EQ(APP_PLAN_OP_ROUTE, plan.steps[0].opcode);
    TEST_ASSERT_EQ(4, plan.steps[0].arg0);
    TEST_ASSERT_EQ(7, plan.steps[0].arg1);
    TEST_ASSERT_EQ(APP_PLAN_OP_MANIPULATE, plan.steps[1].opcode);
    TEST_ASSERT_EQ(9, plan.steps[1].arg0);
    TEST_ASSERT_EQ(1, plan.steps[1].arg1);
}

void
test_plan_executor_rejects_invalid_opcode(void)
{
    const uint8_t payload[] = {1u, 0xFFu, 1u, 2u};
    app_plan_t plan = {0};

    TEST_ASSERT(!app_plan_executor_decode(payload, sizeof(payload), &plan));
}
