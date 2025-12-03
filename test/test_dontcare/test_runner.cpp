// Standalone test runner for DONTCARE/wildcard tests
// This file is used when running test_dontcare in isolation

#include "test_dontcare.hpp"

unifiedStateMachine* sm = nullptr;

void setUp() {
    delete sm;
    sm = new unifiedStateMachine();
    sm->setDebugMode(false);
    sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    addDummyPagesForTesting(sm, 127);  // Need more pages for wildcard tests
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
    register_dontcare_tests();
    UNITY_END();
}

void loop() {}
#else
int main(int argc, char** argv) {
    UNITY_BEGIN();
    register_dontcare_tests();
    return UNITY_END();
}
#endif

