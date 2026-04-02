#include "app_match_state.h"
#include "host_test.h"

void test_match_state_transitions(void) {
    app_match_state_t state = {0};

    app_match_state_init(&state);
    TEST_ASSERT_EQ(APP_MATCH_STATE_PRESTART, state.kind);

    TEST_ASSERT(app_match_state_transition(&state, APP_MATCH_STATE_READY));
    TEST_ASSERT_EQ(APP_MATCH_STATE_READY, state.kind);

    TEST_ASSERT(app_match_state_transition(&state, APP_MATCH_STATE_RUNNING));
    TEST_ASSERT_EQ(APP_MATCH_STATE_RUNNING, state.kind);

    TEST_ASSERT(app_match_state_transition(&state, APP_MATCH_STATE_FINISHED));
    TEST_ASSERT_EQ(APP_MATCH_STATE_FINISHED, state.kind);

    TEST_ASSERT(!app_match_state_transition(&state, APP_MATCH_STATE_READY));
    TEST_ASSERT_EQ(APP_MATCH_STATE_FINISHED, state.kind);
}
