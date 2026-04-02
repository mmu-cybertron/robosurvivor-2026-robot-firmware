#include "app_fallback.h"
#include "host_test.h"

void test_fallback_transitions(void) {
    app_fallback_t fallback = {0};

    app_fallback_init(&fallback);
    TEST_ASSERT_EQ(APP_FALLBACK_IDLE, fallback.mode);
    TEST_ASSERT_EQ(0, fallback.attempts);

    TEST_ASSERT(app_fallback_on_failure(&fallback));
    TEST_ASSERT_EQ(APP_FALLBACK_ROUTE_RECOVERY, fallback.mode);
    TEST_ASSERT_EQ(1, fallback.attempts);

    TEST_ASSERT(app_fallback_on_failure(&fallback));
    TEST_ASSERT_EQ(APP_FALLBACK_MANIPULATOR_RECOVERY, fallback.mode);
    TEST_ASSERT_EQ(2, fallback.attempts);

    TEST_ASSERT(!app_fallback_on_failure(&fallback));
    TEST_ASSERT_EQ(APP_FALLBACK_ABORTED, fallback.mode);
    TEST_ASSERT_EQ(3, fallback.attempts);

    TEST_ASSERT(app_fallback_on_success(&fallback));
    TEST_ASSERT_EQ(APP_FALLBACK_IDLE, fallback.mode);
    TEST_ASSERT_EQ(0, fallback.attempts);
}
