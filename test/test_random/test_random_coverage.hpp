#pragma once
#ifdef ARDUINO
    #include <Arduino.h>
#endif
#include "../test_common.hpp"
#include <enhanced_unity.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

// Random coverage test constants
#define RANDOM_TEST_MIN_STATES 5
#define RANDOM_TEST_STATE_RANGE 8
#define RANDOM_TEST_MIN_EVENTS 3
#define RANDOM_TEST_EVENT_RANGE 6
#define RANDOM_TEST_SETUP_ITERATIONS 15
#define RANDOM_TEST_PROCESS_ITERATIONS 30
#define RANDOM_TEST_NESTED_ITERATIONS 10
#define RANDOM_TEST_EXTENDED_ITERATIONS 50
#define RANDOM_TEST_MAX_SCORE 10000
#define RANDOM_TEST_MAX_STATE_ID 30
#define RANDOM_TEST_FUZZ_ITERATIONS 100

// Helper macro for simpler eventState calls
#define SM_EVENT(e) sm->eventState(static_cast<EVENT_t>(e), -1, sm->getStatePage(), sm->getStateButton())

// =============================================================================
// RANDOM TESTING AND COVERAGE
// =============================================================================

void test_random_001_state_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_001_state_transitions", "test_random_coverage.hpp", __LINE__);
    // Set up a random state machine configuration
    uint8_t numStates = RANDOM_TEST_MIN_STATES + (getRandomNumber() % RANDOM_TEST_STATE_RANGE);
    uint8_t numEvents = RANDOM_TEST_MIN_EVENTS + (getRandomNumber() % RANDOM_TEST_EVENT_RANGE);
    
    sm->putPage(1);
    sm->putButton(0);
    
    // Add random transitions
    for (int i = 0; i < RANDOM_TEST_SETUP_ITERATIONS; i++) {
        uint8_t fromState = 1 + (getRandomNumber() % numStates);
        uint8_t event = getRandomNumber() % numEvents;
        uint8_t toState = 1 + (getRandomNumber() % numStates);
        
        sm->addTransition(fromState, 0, static_cast<EVENT_t>(event), toState, 0);
    }
    
    // Process random events
    for (int i = 0; i < RANDOM_TEST_PROCESS_ITERATIONS; i++) {
        uint8_t event = getRandomNumber() % numEvents;
        SM_EVENT(event);
        uint8_t afterState = sm->getStatePage();
        
        // State should be valid
        TEST_ASSERT_TRUE_DEBUG(afterState > 0 && afterState < numStates + 2);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_002_event_sequences() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_002_event_sequences", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Set up a small predictable state machine
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(1), 3, 0);
    sm->addTransition(3, 0, static_cast<EVENT_t>(1), 1, 0);
    sm->addTransition(DONT_CARE_PAGE, 0, static_cast<EVENT_t>(0), 1, 0);  // Reset
    
    // Generate random event sequences
    for (int seq = 0; seq < 5; seq++) {
        SM_EVENT(0);  // Reset to state 1
        
        for (int i = 0; i < RANDOM_TEST_NESTED_ITERATIONS; i++) {
            uint8_t event = getRandomNumber() % 3;
            SM_EVENT(event);
            
            // Verify state is always valid
            uint8_t state = sm->getStatePage();
            TEST_ASSERT_TRUE_DEBUG(state > 0 && state < 4);
        }
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_003_scoreboard_operations() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_003_scoreboard_operations", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    
    // Random scoreboard operations
    for (int i = 0; i < RANDOM_TEST_EXTENDED_ITERATIONS; i++) {
        uint8_t segment = getRandomNumber() % 4;  // Valid scoreboard segment indices
        uint32_t score = getRandomNumber() % RANDOM_TEST_MAX_SCORE;
        
        sm->setScoreboard(score, 0, segment);
        uint32_t retrieved = sm->getScoreboard(0, segment);
        
        TEST_ASSERT_EQUAL_UINT32_DEBUG(score, retrieved);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_004_state_definitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_004_state_definitions", "test_random_coverage.hpp", __LINE__);
    // Add random state definitions
    for (int i = 0; i < RANDOM_TEST_SETUP_ITERATIONS; i++) {
        uint8_t stateId = getRandomNumber() % RANDOM_TEST_MAX_STATE_ID;
        menuDescriptionRuntime menu;
        menu.menu = stateId;
        menu.menuType = 1;
        menu.desc = "RandomState";
        
        validationResult result = sm->addPage(menu);
        // Should be valid, duplicate, or max exceeded
        TEST_ASSERT_TRUE_DEBUG(result == validationResult::VALID || 
                        result == validationResult::DUPLICATE_PAGE ||
                        result == validationResult::MAX_PAGES_EXCEEDED);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_005_fuzz_event_processing() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_005_fuzz_event_processing", "test_random_coverage.hpp", __LINE__);
    sm->setDebugMode(false);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 2, 0);  // Wildcard: match any valid event from page 1
    sm->addTransition(2, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 1, 0);  // Wildcard: match any valid event from page 2

    // Fuzz with random events that should trigger transitions
    for (int i = 0; i < RANDOM_TEST_FUZZ_ITERATIONS; i++) {
        uint8_t beforePage = sm->getStatePage();
        uint8_t event = getRandomNumber() % (DONT_CARE_EVENT - 1);
        SM_EVENT(event);
        uint8_t afterPage = sm->getStatePage();
        
        // State should toggle between 1 and 2
        TEST_ASSERT_TRUE_DEBUG(afterPage == 1 || afterPage == 2);
        TEST_ASSERT_NOT_EQUAL_DEBUG(beforePage, afterPage);
    }
    sm->setDebugMode(false);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_006_complex_graphs() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_006_complex_graphs", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Create random complex state graph
    uint8_t numNodes = 5 + (getRandomNumber() % 10);  // 5-14 nodes
    
    for (uint8_t i = 1; i <= numNodes; i++) {
        for (int j = 1; j < 4; j++) {  // 3 events per state
            uint8_t targetState = 1 + (getRandomNumber() % numNodes);
            sm->addTransition(i, 0, static_cast<EVENT_t>(j), targetState, 0);
        }
    }
    
    // Random walk through the graph
    for (int i = 0; i < RANDOM_TEST_EXTENDED_ITERATIONS; i++) {
        uint8_t event = 1 + (getRandomNumber() % 3);
        SM_EVENT(event);
        uint8_t afterState = sm->getStatePage();
        
        TEST_ASSERT_GREATER_THAN_UINT32_DEBUG(0, afterState);
        TEST_ASSERT_LE_UINT32_DEBUG(numNodes, afterState);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_007_stress_testing() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_007_stress_testing", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Set up rapid-fire transitions
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(2), 3, 0);
    sm->addTransition(3, 0, static_cast<EVENT_t>(3), 4, 0);
    sm->addTransition(4, 0, static_cast<EVENT_t>(4), 1, 0);
    
    uint32_t startTime = millis();
    
    // Stress test with random rapid events
    for (int i = 0; i < 500; i++) {
        uint8_t currentState = sm->getStatePage();
        uint8_t event = currentState;  // Appropriate event for current state
        
        // Add some randomness
        if (getRandomNumber() % 10 == 0) {
            event = getRandomEvent();  // Random event 10% of the time
        }
        
        SM_EVENT(event);
        
        // Verify we're still in valid state
        uint8_t newState = sm->getStatePage();
        TEST_ASSERT_GREATER_THAN_UINT32_DEBUG(0, newState);
        TEST_ASSERT_LESS_THAN_DEBUG(5, newState);
    }
    
    uint32_t elapsed = millis() - startTime;
    TEST_ASSERT_LESS_THAN_DEBUG(1000, elapsed);  // Should complete within 1 second
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_008_validation_scenarios() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_008_validation_scenarios", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Add random transitions and check validation
    for (int i = 0; i < 25; i++) {
        uint8_t fromState = getRandomPage();
        uint8_t event = getRandomEvent();
        uint8_t toState = getRandomPage();
        
        validationResult result = sm->addTransition(fromState, 0, static_cast<EVENT_t>(event), toState, 0);
        
        // Any valid result is acceptable - the point is that it doesn't crash
        // Possible results: VALID, DUPLICATE_TRANSITION, MAX_TRANSITIONS_EXCEEDED,
        // INVALID_PAGE_ID, INVALID_EVENT_ID, INVALID_BUTTON_ID
        TEST_ASSERT_TRUE_DEBUG(result == validationResult::VALID || 
                        result == validationResult::DUPLICATE_TRANSITION ||
                        result == validationResult::MAX_TRANSITIONS_EXCEEDED ||
                        result == validationResult::INVALID_PAGE_ID ||
                        result == validationResult::INVALID_EVENT_ID ||
                        result == validationResult::INVALID_BUTTON_ID);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_009_scoreboard_stress() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_009_scoreboard_stress", "test_random_coverage.hpp", __LINE__);
    sm->putPage(0);
    
    // Random scoreboard stress test
    for (int i = 0; i < 200; i++) {
        uint8_t segmentIndex = getRandomNumber() % 4;
        uint32_t score = getRandomNumber();
        
        sm->setScoreboard(score, 0, segmentIndex);
        
        // Occasionally read it back
        if (i % 10 == 0) {
            uint32_t retrieved = sm->getScoreboard(0, segmentIndex);
            TEST_ASSERT_EQUAL_UINT32_DEBUG(score, retrieved);
        }
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_010_mixed_operations() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_010_mixed_operations", "test_random_coverage.hpp", __LINE__);
    sm->putPage(getRandomPage());
    sm->putButton(0);
    
    // Mixed random operations
    for (int i = 0; i < 100; i++) {
        uint8_t operation = getRandomNumber() % 4;
        
        switch (operation) {
            case 0:  // Add transition
                sm->addTransition(getRandomPage(), 0, static_cast<EVENT_t>(getRandomEvent()), getRandomPage(), 0);
                break;
                
            case 1:  // Process event
                SM_EVENT(getRandomEvent());
                break;
                
            case 2:  // Set scoreboard
                sm->setScoreboard(getRandomNumber() % 1000, 0, getRandomNumber() % 4);
                break;
                
            case 3: {  // Add page
                menuDescriptionRuntime menu;
                menu.menu = getRandomPage();
                menu.menuType = 1;
                menu.desc = "RandomPage";
                sm->addPage(menu);
                break;
            }
        }
        
        // Verify state machine is still consistent
        uint8_t currentState = sm->getStatePage();
        TEST_ASSERT_LESS_THAN_DEBUG(DONT_CARE_PAGE, currentState);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_011_performance_validation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_011_performance_validation", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Build random state machine
    for (int i = 0; i < 30; i++) {
        sm->addTransition(getRandomPage(), 0, static_cast<EVENT_t>(getRandomEvent()), getRandomPage(), 0);
    }
    
    uint32_t start = micros();
    
    // Random performance test
    for (int i = 0; i < 200; i++) {
        SM_EVENT(getRandomEvent());
    }
    
    uint32_t elapsed = micros() - start;
    
    // Should complete within reasonable time
    TEST_ASSERT_LESS_THAN_DEBUG(50000, elapsed);  // Less than 50ms
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_012_statistics_validation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_012_statistics_validation", "test_random_coverage.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(2), 1, 0);
    
    stateMachineStats before = sm->getStatistics();
    
    // Random event processing - totalTransitions counts ALL events processed
    for (int i = 0; i < 50; i++) {
        uint8_t event = getRandomEvent();
        SM_EVENT(event);
    }
    
    stateMachineStats after = sm->getStatistics();
    
    // Verify statistics increased (totalTransitions counts all event processing attempts)
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.totalTransitions + 50, after.totalTransitions);
    // stateChanges only counts successful transitions (events 1 or 2 from correct page)
    TEST_ASSERT_GE_UINT32_DEBUG(after.stateChanges, before.stateChanges);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_013_comprehensive_coverage() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_013_comprehensive_coverage", "test_random_coverage.hpp", __LINE__);
    // Comprehensive random test covering all major functionality
    for (int round = 0; round < 3; round++) {
        delete sm;
        sm = new unifiedStateMachine();
        sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
        addDummyPagesForTesting(sm, 50);
        
        uint8_t initialState = getRandomPage() % 50;
        sm->putPage(initialState);
        sm->putButton(0);
        
        // Random transitions
        for (int i = 0; i < 20; i++) {
            sm->addTransition(getRandomPage() % 50, 0, static_cast<EVENT_t>(getRandomEvent()), getRandomPage() % 50, 0);
        }
        
        // Random scoreboards
        for (int i = 0; i < 4; i++) {
            sm->setScoreboard(getRandomNumber() % 1000, 0, i);
        }
        
        // Random event processing
        for (int i = 0; i < 25; i++) {
            SM_EVENT(getRandomEvent());
        }
        
        // Verify final state is valid
        uint8_t finalState = sm->getStatePage();
        TEST_ASSERT_LESS_THAN_DEBUG(DONT_CARE_PAGE, finalState);
        
        // Verify statistics are reasonable
        stateMachineStats stats = sm->getStatistics();
        TEST_ASSERT_LESS_THAN_DEBUG(DONT_CARE_PAGE - 10, stats.totalTransitions);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_014_memory_safety() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_014_memory_safety", "test_random_coverage.hpp", __LINE__);
    // Test memory safety with random operations
    for (int i = 0; i < 50; i++) {
        delete sm;
        sm = new unifiedStateMachine();
        sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
        addDummyPagesForTesting(sm, 50);
        
        sm->putPage(getRandomPage() % 50);
        sm->putButton(0);
        
        // Random operations that could cause memory issues
        sm->addTransition(getRandomPage() % 50, 0, static_cast<EVENT_t>(getRandomEvent()), getRandomPage() % 50, 0);
        
        SM_EVENT(getRandomEvent());
        
        uint8_t state = sm->getStatePage();
        TEST_ASSERT_LESS_THAN_DEBUG(DONT_CARE_PAGE, state);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_random_015_robustness_verification() {
    ENHANCED_UNITY_START_TEST_METHOD("test_random_015_robustness_verification", "test_random_coverage.hpp", __LINE__);
    // Final comprehensive robustness test
    for (int iteration = 0; iteration < 2; iteration++) {
        delete sm;
        sm = new unifiedStateMachine();
        sm->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
        addDummyPagesForTesting(sm, 50);
        
        // Random configuration
        uint8_t numPages = 5 + (getRandomNumber() % 15);
        uint8_t numTransitions = 10 + (getRandomNumber() % 30);
        
        sm->putPage(getRandomNumber() % numPages);
        sm->putButton(0);
        
        // Random transitions
        for (uint8_t i = 0; i < numTransitions; i++) {
            sm->addTransition(getRandomNumber() % numPages, 0, static_cast<EVENT_t>(getRandomEvent()), getRandomNumber() % numPages, 0);
        }
        
        // Random operations
        for (int i = 0; i < 50; i++) {
            uint8_t op = getRandomNumber() % 4;
            
            switch (op) {
                case 0:
                    SM_EVENT(getRandomEvent());
                    break;
                case 1:
                    sm->setScoreboard(getRandomNumber(), 0, getRandomNumber() % 4);
                    break;
                case 2:
                    sm->getStatistics();
                    break;
                case 3:
                    sm->getStatePage();
                    break;
            }
        }
        
        // Final validation
        uint8_t finalState = sm->getStatePage();
        TEST_ASSERT_LESS_THAN_DEBUG(numPages + 10, finalState);
        
        stateMachineStats stats = sm->getStatistics();
        TEST_ASSERT_LESS_THAN_DEBUG(1000, stats.totalTransitions);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Unity test registration
inline void register_random_coverage_tests() {
    RUN_TEST_DEBUG(test_random_001_state_transitions);
    RUN_TEST_DEBUG(test_random_002_event_sequences);
    RUN_TEST_DEBUG(test_random_003_scoreboard_operations);
    RUN_TEST_DEBUG(test_random_004_state_definitions);
    RUN_TEST_DEBUG(test_random_005_fuzz_event_processing);
    RUN_TEST_DEBUG(test_random_006_complex_graphs);
    RUN_TEST_DEBUG(test_random_007_stress_testing);
    RUN_TEST_DEBUG(test_random_008_validation_scenarios);
    RUN_TEST_DEBUG(test_random_009_scoreboard_stress);
    RUN_TEST_DEBUG(test_random_010_mixed_operations);
    RUN_TEST_DEBUG(test_random_011_performance_validation);
    RUN_TEST_DEBUG(test_random_012_statistics_validation);
    RUN_TEST_DEBUG(test_random_013_comprehensive_coverage);
    RUN_TEST_DEBUG(test_random_014_memory_safety);
    RUN_TEST_DEBUG(test_random_015_robustness_verification);
}
