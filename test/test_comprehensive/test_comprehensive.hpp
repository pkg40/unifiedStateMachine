#pragma once
#ifdef ARDUINO
    #include <Arduino.h>
#endif

#define BUILDING_TEST_RUNNER_BUNDLE 1
#include "../test_common.hpp"
#include <enhanced_unity.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

#ifndef BUILDING_TEST_RUNNER_BUNDLE
// Intentionally empty when not bundled by the runner
#else

// =============================================================================
// Test configuration constants
// =============================================================================
#define COMP_TEST_SMALL_LIMIT 10
#define COMP_TEST_MEDIUM_ITERATIONS 50
#define COMP_TEST_STRESS_ITERATIONS 200
#define COMP_TEST_STATE_A 5
#define COMP_TEST_STATE_B 10
#define COMP_TEST_INVALID_EVENT 99

// =============================================================================
// COMPREHENSIVE STATE MACHINE TESTS
// Ported from staticImprovedStateMachine
// =============================================================================

void test_comp_001_basic_instantiation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_001_basic_instantiation", "test_comprehensive.hpp", __LINE__);
    TEST_ASSERT_NOT_NULL_DEBUG(sm);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_002_initial_page_setting() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_002_initial_page_setting", "test_comprehensive.hpp", __LINE__);
    sm->putPage(COMP_TEST_STATE_A);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(COMP_TEST_STATE_A, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_003_multiple_page_settings() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_003_multiple_page_settings", "test_comprehensive.hpp", __LINE__);
    for (uint8_t i = 0; i < COMP_TEST_SMALL_LIMIT; i++) {
        sm->putPage(i);
        TEST_ASSERT_EQUAL_UINT8_DEBUG(i, sm->getStatePage());
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_004_page_boundaries() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_004_page_boundaries", "test_comprehensive.hpp", __LINE__);
    sm->putPage(COMP_TEST_STATE_A);
    sm->putButton(0);
    sm->addTransition(COMP_TEST_STATE_A, 0, eventDOWN, COMP_TEST_STATE_B, 0);
    
    uint8_t savedPage = sm->getStatePage();
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    uint8_t newPage = sm->getStatePage();
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(COMP_TEST_STATE_A, savedPage);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(COMP_TEST_STATE_B, newPage);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_005_basic_transition() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_005_basic_transition", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    validationResult result = sm->addTransition(1, 0, eventDOWN, 2, 0);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::VALID), static_cast<uint8_t>(result));
    
    uint8_t oldPage = sm->getStatePage();
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    uint8_t newPage = sm->getStatePage();
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, newPage);
    TEST_ASSERT_TRUE_DEBUG(oldPage != newPage);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_006_no_matching_transition() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_006_no_matching_transition", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    
    uint8_t oldPage = sm->getStatePage();
    sm->eventState(static_cast<EVENT_t>(COMP_TEST_INVALID_EVENT), -1, sm->getStatePage(), sm->getStateButton());
    uint8_t newPage = sm->getStatePage();
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(oldPage, newPage); // Should stay same
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_007_circular_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_007_circular_transitions", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventRIGHT, 3, 0);
    sm->addTransition(3, 0, eventLEFT, 1, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton()); // 1->2
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    sm->eventState(eventRIGHT, -1, sm->getStatePage(), sm->getStateButton()); // 2->3
    TEST_ASSERT_EQUAL_UINT8_DEBUG(3, sm->getStatePage());
    
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton()); // 3->1
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_008_self_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_008_self_transitions", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, eventDOWN, 1, 0); // Self-loop
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_009_wildcard_page_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_009_wildcard_page_transitions", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    
    // Test from different page
    sm->putPage(42);
    sm->addTransition(DONT_CARE_PAGE, 0, eventUP, 50, 0);
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(50, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_010_wildcard_event_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_010_wildcard_event_transitions", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    // Any event should trigger the transition
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_011_boundary_pages() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_011_boundary_pages", "test_comprehensive.hpp", __LINE__);
    // Test page 0
    sm->putPage(0);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(0, sm->getStatePage());
    
    // Test high page number
    sm->putPage(SM_MAX_PAGES - 1);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(SM_MAX_PAGES - 1, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_012_rapid_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_012_rapid_transitions", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Set up circular transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    sm->addTransition(3, 0, eventDOWN, 1, 0);
    
    // Rapid fire transitions
    for (int i = 0; i < COMP_TEST_MEDIUM_ITERATIONS; i++) {
        sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
        uint8_t page = sm->getStatePage();
        TEST_ASSERT_TRUE_DEBUG(page >= 1 && page <= 3);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_013_statistics_tracking() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_013_statistics_tracking", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    
    stateMachineStats initialStats = sm->getStatistics();
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    stateMachineStats afterStats = sm->getStatistics();
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initialStats.totalTransitions + 1, afterStats.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initialStats.stateChanges + 1, afterStats.stateChanges);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_014_failed_transition_statistics() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_014_failed_transition_statistics", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    
    stateMachineStats initialStats = sm->getStatistics();
    sm->eventState(static_cast<EVENT_t>(COMP_TEST_INVALID_EVENT), -1, sm->getStatePage(), sm->getStateButton());
    stateMachineStats afterStats = sm->getStatistics();
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initialStats.failedTransitions + 1, afterStats.failedTransitions);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_015_statistics_accumulation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_015_statistics_accumulation", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventUP, 1, 0);
    
    stateMachineStats initial = sm->getStatistics();
    for (int i = 0; i < 10; i++) {
        if (sm->getStatePage() == 1) {
            sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
        } else {
            sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
        }
    }
    stateMachineStats final_stats = sm->getStatistics();
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initial.totalTransitions + 10, final_stats.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initial.stateChanges + 10, final_stats.stateChanges);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_016_scoreboard_functionality() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_016_scoreboard_functionality", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->setScoreboard(100, 0, 1);  // button 0, segment 1
    sm->setScoreboard(200, 0, 2);  // button 0, segment 2
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(100, sm->getScoreboard(0, 1));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(200, sm->getScoreboard(0, 2));
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_017_scoreboard_boundaries() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_017_scoreboard_boundaries", "test_comprehensive.hpp", __LINE__);
    sm->setScoreboard(0xFFFFFFFF, 0, 0);  // button 0, segment 0
    sm->setScoreboard(0, 0, 1);           // button 0, segment 1
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0xFFFFFFFF, sm->getScoreboard(0, 0));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0, sm->getScoreboard(0, 1));
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_018_validation_result_enumeration() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_018_validation_result_enumeration", "test_comprehensive.hpp", __LINE__);
    
    // Test that all validation result values are properly defined
    TEST_ASSERT_EQUAL_INT_DEBUG(0, static_cast<int>(validationResult::VALID));
    TEST_ASSERT_EQUAL_INT_DEBUG(0, static_cast<int>(validationResult::SUCCESS));
    TEST_ASSERT_EQUAL_INT_DEBUG(1, static_cast<int>(validationResult::INVALID_PAGE_ID));
    TEST_ASSERT_EQUAL_INT_DEBUG(2, static_cast<int>(validationResult::INVALID_BUTTON_ID));
    TEST_ASSERT_EQUAL_INT_DEBUG(3, static_cast<int>(validationResult::INVALID_EVENT_ID));
    TEST_ASSERT_EQUAL_INT_DEBUG(4, static_cast<int>(validationResult::INVALID_TRANSITION));
    TEST_ASSERT_EQUAL_INT_DEBUG(5, static_cast<int>(validationResult::DUPLICATE_TRANSITION));
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_019_error_description_methods() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_019_error_description_methods", "test_comprehensive.hpp", __LINE__);
    
    // Test that error descriptions are available
    const char* desc;
    
    desc = sm->getErrorDescription(validationResult::VALID);
    TEST_ASSERT_NOT_NULL_DEBUG(desc);
    
    desc = sm->getErrorDescription(validationResult::INVALID_PAGE_ID);
    TEST_ASSERT_NOT_NULL_DEBUG(desc);
    
    desc = sm->getErrorDescription(validationResult::DUPLICATE_TRANSITION);
    TEST_ASSERT_NOT_NULL_DEBUG(desc);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_020_validation_toggle() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_020_validation_toggle", "test_comprehensive.hpp", __LINE__);
    
    // Test default validation state
    TEST_ASSERT_TRUE_DEBUG(sm->isValidationEnabled());
    
    // Test disabling validation
    sm->enableValidation(false);
    TEST_ASSERT_FALSE_DEBUG(sm->isValidationEnabled());
    
    // Test re-enabling validation
    sm->enableValidation(true);
    TEST_ASSERT_TRUE_DEBUG(sm->isValidationEnabled());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_021_random_state_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_021_random_state_transitions", "test_comprehensive.hpp", __LINE__);
    
    uint8_t numStates = 5 + (getRandomNumber() % 8); // 5-12 states
    uint8_t numEvents = 3 + (getRandomNumber() % 6); // 3-8 events
    
    sm->putPage(1);
    sm->putButton(0);
    
    // Add random transitions
    for (int i = 0; i < 15; i++) {
        uint8_t fromPage = 1 + (getRandomNumber() % numStates);
        uint8_t event = getRandomNumber() % numEvents;
        uint8_t toPage = 1 + (getRandomNumber() % numStates);
        
        sm->addTransition(fromPage, 0, static_cast<EVENT_t>(event), toPage, 0);
    }
    
    // Process random events
    for (int i = 0; i < 30; i++) {
        uint8_t event = getRandomNumber() % numEvents;
        sm->eventState(static_cast<EVENT_t>(event), -1, sm->getStatePage(), sm->getStateButton());
        uint8_t afterPage = sm->getStatePage();
        
        // Page should be valid
        TEST_ASSERT_TRUE_DEBUG(afterPage < numStates + 2);
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_022_circular_dependency_navigation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_022_circular_dependency_navigation", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Create circular dependencies
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    sm->addTransition(3, 0, eventDOWN, 4, 0);
    sm->addTransition(4, 0, eventDOWN, 1, 0); // Circular back to 1
    
    // Test circular navigation
    for (int i = 0; i < 20; i++) {
        uint8_t expectedPage = 1 + ((i + 1) % 4);
        sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
        TEST_ASSERT_EQUAL_UINT8_DEBUG(expectedPage, sm->getStatePage());
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_023_self_referencing_states() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_023_self_referencing_states", "test_comprehensive.hpp", __LINE__);
    sm->putPage(10);
    sm->putButton(0);
    
    // Self-referencing state
    sm->addTransition(10, 0, eventDOWN, 10, 0);
    sm->addTransition(10, 0, eventUP, 11, 0);
    
    // Test self-reference
    for (int i = 0; i < 5; i++) {
        sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
        TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    }
    
    // Test exit from self-reference
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(11, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_024_stress_many_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_024_stress_many_transitions", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Add many transitions
    for (uint8_t i = 1; i < 30; i++) {
        sm->addTransition(i, 0, eventDOWN, i + 1, 0);
    }
    
    // Navigate through all states
    for (int i = 0; i < 29; i++) {
        sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    }
    TEST_ASSERT_EQUAL_UINT8_DEBUG(30, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_comp_025_multiple_buttons() {
    ENHANCED_UNITY_START_TEST_METHOD("test_comp_025_multiple_buttons", "test_comprehensive.hpp", __LINE__);
    sm->putPage(1);
    
    // Different transitions for different buttons
    sm->addTransition(1, 0, eventDOWN, 10, 0);
    sm->addTransition(1, 1, eventDOWN, 20, 0);
    sm->addTransition(1, 2, eventDOWN, 30, 0);
    
    // Test button 0
    sm->putButton(0);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    
    // Test button 1
    sm->putPage(1);
    sm->putButton(1);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(20, sm->getStatePage());
    
    // Test button 2
    sm->putPage(1);
    sm->putButton(2);
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(30, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// =============================================================================
// Registration function
// =============================================================================
void register_comprehensive_tests() {
    RUN_TEST_DEBUG(test_comp_001_basic_instantiation);
    RUN_TEST_DEBUG(test_comp_002_initial_page_setting);
    RUN_TEST_DEBUG(test_comp_003_multiple_page_settings);
    RUN_TEST_DEBUG(test_comp_004_page_boundaries);
    RUN_TEST_DEBUG(test_comp_005_basic_transition);
    RUN_TEST_DEBUG(test_comp_006_no_matching_transition);
    RUN_TEST_DEBUG(test_comp_007_circular_transitions);
    RUN_TEST_DEBUG(test_comp_008_self_transitions);
    RUN_TEST_DEBUG(test_comp_009_wildcard_page_transitions);
    RUN_TEST_DEBUG(test_comp_010_wildcard_event_transitions);
    RUN_TEST_DEBUG(test_comp_011_boundary_pages);
    RUN_TEST_DEBUG(test_comp_012_rapid_transitions);
    RUN_TEST_DEBUG(test_comp_013_statistics_tracking);
    RUN_TEST_DEBUG(test_comp_014_failed_transition_statistics);
    RUN_TEST_DEBUG(test_comp_015_statistics_accumulation);
    RUN_TEST_DEBUG(test_comp_016_scoreboard_functionality);
    RUN_TEST_DEBUG(test_comp_017_scoreboard_boundaries);
    RUN_TEST_DEBUG(test_comp_018_validation_result_enumeration);
    RUN_TEST_DEBUG(test_comp_019_error_description_methods);
    RUN_TEST_DEBUG(test_comp_020_validation_toggle);
    RUN_TEST_DEBUG(test_comp_021_random_state_transitions);
    RUN_TEST_DEBUG(test_comp_022_circular_dependency_navigation);
    RUN_TEST_DEBUG(test_comp_023_self_referencing_states);
    RUN_TEST_DEBUG(test_comp_024_stress_many_transitions);
    RUN_TEST_DEBUG(test_comp_025_multiple_buttons);
}

#endif // BUILDING_TEST_RUNNER_BUNDLE

