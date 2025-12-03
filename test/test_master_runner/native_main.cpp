// Native platform main entry point for test runner
#ifdef CONFIGMGR_NATIVE

#include "../test_common.hpp"
#include <enhanced_unity.hpp>
#include "../test_basic/test_basic_functionality.hpp"
#include "../test_dontcare/test_dontcare.hpp"
#include "../test_persistence/test_persistence.hpp"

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
    sm->setDebugMode(false);
    delete sm;
    sm = nullptr;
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
    
    return UNITY_END();
}

#endif // CONFIGMGR_NATIVE

