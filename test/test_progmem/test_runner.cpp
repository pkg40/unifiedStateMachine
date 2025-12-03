// Standalone runner for PROGMEM tests
// This file can be used to run just the PROGMEM tests in isolation

#ifndef BUILDING_TEST_RUNNER_BUNDLE
    #define BUILDING_TEST_RUNNER_BUNDLE 1
#endif

#include "test_progmem.hpp"

// Define the shared test state machine for standalone runs
#ifndef TEST_MASTER_RUNNER
    unifiedStateMachine* sm = nullptr;
    
    void setUp() {
        // Note: Most PROGMEM tests create their own sm with InitHybrid
        // This is just a fallback for tests that don't
        if (sm == nullptr) {
            sm = new unifiedStateMachine();
            sm->setDebugMode(false);
            sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
        }
    }
    
    void tearDown() {
        if (sm != nullptr) {
            sm->setDebugMode(false);
            delete sm;
            sm = nullptr;
        }
    }
    
    void setup() {
        Serial.begin(115200);
        while (!Serial) { delay(10); }
        delay(2000);
        
        UNITY_BEGIN();
        register_progmem_tests();
        UNITY_END();
    }
    
    void loop() {
        // Empty
    }
#endif

