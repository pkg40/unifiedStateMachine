// Test runner for comprehensive tests
// This file is used when running tests individually via PlatformIO

#include <Arduino.h>
#include <unity.h>
#include "../test_common.hpp"
#include "test_comprehensive.hpp"

// Define the shared test state machine
unifiedStateMachine* sm = nullptr;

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

void setup() {
    delay(2000);
    UNITY_BEGIN();
    register_comprehensive_tests();
    UNITY_END();
}

void loop() {
}

