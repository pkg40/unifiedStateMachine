// Native platform test entry point
// This file is only compiled for native platform tests

#ifdef CONFIGMGR_NATIVE

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// Include Unity
#include <unity.h>

// Include the state machine
#include "unifiedStateMachine.hpp"

// Include the source implementation directly
#include "unifiedStateMachine.cpp"
#include "iUnifiedStateMachine.cpp"

// Include test headers
#include "../test/test_common.hpp"
#include "../test/test_basic/test_basic_functionality.hpp"
#include "../test/test_dontcare/test_dontcare.hpp"
#include "../test/test_persistence/test_persistence.hpp"

// Define the shared test state machine
unifiedStateMachine* sm = nullptr;

// Unity lifecycle hooks
void setUp() {
    delete sm;
    sm = new unifiedStateMachine();
    sm->setDebugMode(false);
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    addDummyPagesForTesting(sm, 50);
}

void tearDown() {
    if (sm != nullptr) {
        sm->setDebugMode(false);
        delete sm;
        sm = nullptr;
    }
}

int main(int argc, char** argv) {
    printf("========================================\n");
    printf("  UNIFIED STATE MACHINE TEST SUITE\n");
    printf("        (Native Platform)\n");
    printf("========================================\n\n");
    
    UNITY_BEGIN();
    
    printf("--- Running Basic Tests ---\n");
    register_basic_tests();
    
    printf("\n--- Running DONTCARE Tests ---\n");
    register_dontcare_tests();
    
    printf("\n--- Running Persistence Tests ---\n");
    register_persistence_tests();
    
    int result = UNITY_END();
    
    printf("\n========================================\n");
    printf("  TEST RUN COMPLETE\n");
    printf("========================================\n");
    
    return result;
}

#endif // CONFIGMGR_NATIVE

