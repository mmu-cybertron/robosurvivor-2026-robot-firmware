#include <stdio.h>

#include "host_test.h"

int main(void) {
    test_layout_candidate_filtering();
    test_plan_executor_decodes_steps();
    test_plan_executor_rejects_invalid_opcode();
    test_route_wrapper_validation();
    test_fallback_transitions();
    test_match_state_transitions();

    puts("host firmware tests passed");
    return 0;
}
