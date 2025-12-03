#ifndef CONFIGMGR_NATIVE

// Include test suite headers
#include "../test_basic/test_basic_functionality.hpp"
#include "../test_dontcare/test_dontcare.hpp"
#include "../test_persistence/test_persistence.hpp"
#include "../test_comprehensive/test_comprehensive.hpp"
#include "../test_statistics/test_statistics.hpp"
#include "../test_random/test_random_coverage.hpp"
#include "../test_progmem/test_progmem.hpp"
#include "../test_hybrid/test_hybrid.hpp"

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
    {"Persistence Tests", register_persistence_tests, 0, 0, true, "test_persistence.hpp"},
    {"Comprehensive Tests", register_comprehensive_tests, 0, 0, true, "test_comprehensive.hpp"},
    {"Statistics Tests", register_statistics_tests, 0, 0, true, "test_statistics.hpp"},
    {"Random Coverage Tests", register_random_coverage_tests, 0, 0, true, "test_random_coverage.hpp"},
    {"PROGMEM Tests", register_progmem_tests, 0, 0, true, "test_progmem.hpp"},
    {"Hybrid Tests", register_hybrid_tests, 0, 0, true, "test_hybrid.hpp"}
};

const int NUM_TEST_SUITES = sizeof(testSuites) / sizeof(testSuites[0]);


// Unity lifecycle hooks
void setUp() {
    delete sm;
    sm = new unifiedStateMachine();
    sm->setDebugMode(false);
    // Initialize with runtime tables
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 128, 64);
    // Add dummy pages for testing (up to 100 for statistics tests)
    addDummyPagesForTesting(sm, 100);
}

void tearDown() {
    sm->setDebugMode(false);
    delete sm;
    sm = nullptr;
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        delay(10);  // Wait for USB CDC serial to connect
    }
    delay(5000);  // Additional delay to ensure stability
    Serial.flush();  // Ensure all serial data is transmitted
    
    ENHANCED_UNITY_INIT();

    // Fresh state machine before Unity begins
    delete sm;
    sm = new unifiedStateMachine();
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 128, 64);
    addDummyPagesForTesting(sm, 100);
    sm->setDebugMode(true);

    printf("========================================\n");
    printf("  UNIFIED STATE MACHINE TEST SUITE\n");
    printf("========================================\n");

    UNITY_BEGIN();
    
    // Run each enabled test suite
    for (int i = 0; i < NUM_TEST_SUITES; i++) {
        if (!testSuites[i].enabled) {
            printf("Skipping disabled suite: %s\n", testSuites[i].name);
            continue;
        }
        
        ENHANCED_UNITY_START_TEST_FILE(testSuites[i].name, testSuites[i].testFileName);
        // Reset state before each test suite (sm will be recreated by setUp() for each test)
        testSuites[i].registerFunction();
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

#endif // !CONFIGMGR_NATIVE


