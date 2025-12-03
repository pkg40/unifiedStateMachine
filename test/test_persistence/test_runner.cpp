// Standalone test runner for persistence tests
// This file is used when running test_persistence in isolation

#include "test_persistence.hpp"

unifiedStateMachine* sm = nullptr;

void setUp() {
    delete sm;
    sm = new unifiedStateMachine();
    sm->setDebugMode(false);
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    addDummyPagesForTesting(sm, 127);
}

void tearDown() {
    sm->setDebugMode(false);
    delete sm;
    sm = nullptr;
}

#ifdef ARDUINO
void setup() {
    delay(2000);
    UNITY_BEGIN();
    register_persistence_tests();
    UNITY_END();
}

void loop() {}
#else
int main(int argc, char** argv) {
    UNITY_BEGIN();
    register_persistence_tests();
    return UNITY_END();
}
#endif

