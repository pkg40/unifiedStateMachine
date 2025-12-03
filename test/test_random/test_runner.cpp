// Standalone runner for random coverage tests
// This file can be used to run just the random tests in isolation

#ifndef BUILDING_TEST_RUNNER_BUNDLE
    #define BUILDING_TEST_RUNNER_BUNDLE 1
#endif

#include "test_random_coverage.hpp"

// Define the shared test state machine for standalone runs
#ifndef TEST_MASTER_RUNNER
    unifiedStateMachine* sm = nullptr;
    
    void setUp() {
        delete sm;
        sm = new unifiedStateMachine();
        sm->setDebugMode(false);
        sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
        addDummyPagesForTesting(sm, 100);
    }
    
    void tearDown() {
        sm->setDebugMode(false);
        delete sm;
        sm = nullptr;
    }
    
    void setup() {
        Serial.begin(115200);
        while (!Serial) { delay(10); }
        delay(2000);
        
        UNITY_BEGIN();
        register_random_coverage_tests();
        UNITY_END();
    }
    
    void loop() {
        // Empty
    }
#endif

