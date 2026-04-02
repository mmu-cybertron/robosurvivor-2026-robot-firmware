#ifndef HOST_TEST_H
#define HOST_TEST_H

#include <stdio.h>
#include <stdlib.h>

#define TEST_ASSERT(expr)                                                                          \
    do {                                                                                           \
        if (!(expr)) {                                                                             \
            fprintf(stderr, "%s:%d: assertion failed: %s\n", __FILE__, __LINE__, #expr);           \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

#define TEST_ASSERT_EQ(expected, actual)                                                           \
    do {                                                                                           \
        long long _expected = (long long)(expected);                                               \
        long long _actual = (long long)(actual);                                                   \
        if (_expected != _actual) {                                                                \
            fprintf(stderr, "%s:%d: expected %lld, got %lld\n", __FILE__, __LINE__, _expected,     \
                    _actual);                                                                      \
            exit(1);                                                                               \
        }                                                                                          \
    } while (0)

void test_layout_candidate_filtering(void);
void test_plan_executor_decodes_steps(void);
void test_plan_executor_rejects_invalid_opcode(void);
void test_route_wrapper_validation(void);
void test_fallback_transitions(void);
void test_match_state_transitions(void);

#endif
