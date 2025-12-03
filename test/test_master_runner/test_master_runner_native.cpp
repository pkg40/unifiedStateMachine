// Native platform test runner for unifiedStateMachine
// Includes source files directly for native compilation

#ifdef CONFIGMGR_NATIVE

#include "../test_common.hpp"

// Include test suite headers
#include "../test_basic/test_basic_functionality.hpp"
#include "../test_dontcare/test_dontcare.hpp"
#include "../test_persistence/test_persistence.hpp"

// Include the library source files directly for native testing
#include "../../src/unifiedStateMachine.cpp"
#include "../../src/iUnifiedStateMachine.cpp"

// Define the shared test state machine used by all tests
unifiedStateMachine* sm = nullptr;

// Test suite tracking
struct TestSuite {
    const char* name;
    void (*registerFunction)();
    int testCount;
    int failureCount;
    bool enabled;
    const char* testFileName;
};

// Stack trace test function to help debug crashes
void test_000_stack_trace_debug() {
    ENHANCED_UNITY_START_TEST_METHOD("test_000_stack_trace_debug", __FILE__, __LINE__);
    
    printf("\n=== STACK TRACE DEBUG TEST ===\n");
    printf("This test runs first to help debug any crashes\n");
    printf("Stack trace information will be available if crash occurs\n");
    printf("Current stack pointer: %p\n", __builtin_frame_address(0));
    
    // Test basic functionality that should never crash
    TEST_ASSERT_TRUE_DEBUG(true);
    TEST_ASSERT_FALSE_DEBUG(false);
    TEST_ASSERT_EQUAL_INT_DEBUG(1, 1);
    TEST_ASSERT_NOT_EQUAL_DEBUG(1, 2);
    
    printf("Stack trace test completed successfully\n");
    printf("=====================================\n\n");
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Register stack trace test
void register_stack_trace_test() {
    RUN_TEST_DEBUG(test_000_stack_trace_debug);
}

// Define all test suites
TestSuite testSuites[] = {
    {"Basic Tests", register_basic_tests, 0, 0, true, "test_basic_functionality.hpp"},
    {"DONTCARE Tests", register_dontcare_tests, 0, 0, true, "test_dontcare.hpp"},
    {"Persistence Tests", register_persistence_tests, 0, 0, true, "test_persistence.hpp"}
};

const int NUM_TEST_SUITES = sizeof(testSuites) / sizeof(testSuites[0]);


// Unity lifecycle hooks
void setUp() {
    delete sm;
    sm = new unifiedStateMachine();
    sm->setDebugMode(false);
    // Initialize with runtime tables
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    // Add dummy pages for testing
    addDummyPagesForTesting(sm, 50);
}

void tearDown() {
    if (sm != nullptr) {
        sm->setDebugMode(false);
        delete sm;
        sm = nullptr;
    }
}

void setup() {
    ENHANCED_UNITY_INIT();
    delay(10);

    // Fresh state machine before Unity begins
    delete sm;
    sm = new unifiedStateMachine();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    addDummyPagesForTesting(sm, 50);
    sm->setDebugMode(true);

    printf("========================================\n");
    printf("  UNIFIED STATE MACHINE TEST SUITE\n");
    printf("        (Native Platform)\n");
    printf("========================================\n");

    UNITY_BEGIN();
    
    // Run each enabled test suite
    for (int i = 0; i < NUM_TEST_SUITES; i++) {
        if (!testSuites[i].enabled) {
            printf("Skipping disabled suite: %s\n", testSuites[i].name);
            continue;
        }

        ENHANCED_UNITY_START_TEST_FILE(testSuites[i].name, testSuites[i].testFileName);
        // Reset state before each test suite
        if (sm == nullptr) {
            sm = new unifiedStateMachine();
            sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
            addDummyPagesForTesting(sm, 50);
            sm->setDebugMode(false);
        }
        sm->putPage(0);
        sm->putButton(0);
        
        printf("[SUITE] Starting registration for %s\n", testSuites[i].name);
        try {
            testSuites[i].registerFunction();
            printf("[SUITE] Completed registration for %s\n", testSuites[i].name);
        } catch (const std::exception& ex) {
            printf("[SUITE EXCEPTION] %s threw std::exception: %s\n", testSuites[i].name, ex.what());
        } catch (...) {
            printf("[SUITE EXCEPTION] %s threw unknown exception\n", testSuites[i].name);
        }
        ENHANCED_UNITY_END_TEST_FILE(testSuites[i].name, testSuites[i].testFileName);
    }
    
    // Ensure sm is valid for ENHANCED_UNITY_FINAL_REPORT which may access sm->getDebugMode()
    // tearDown() from the last test deleted sm, so recreate it
    if (sm == nullptr) {
        sm = new unifiedStateMachine();
        sm->setDebugMode(false);
    }
    
    // Print comprehensive summary
    ENHANCED_UNITY_FINAL_REPORT();
}

void test_master_runner() {
    // This is the main test function that orchestrates all test suites
    // The actual test execution is done in setup()
}

void loop() {
}

#endif // CONFIGMGR_NATIVE

