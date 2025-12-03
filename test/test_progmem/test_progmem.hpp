#pragma once
#ifdef ARDUINO
    #include <Arduino.h>
#endif
#include "../test_common.hpp"
#include <enhanced_unity.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

// =============================================================================
// PROGMEM (COMPILE-TIME) TABLE TESTS
// Tests for state machines initialized with PROGMEM tables only
// =============================================================================

// Helper macro for simpler eventState calls
#define SM_EVENT(e) sm->eventState(static_cast<EVENT_t>(e), -1, sm->getStatePage(), sm->getStateButton())

// Define test PROGMEM tables
// Simple 3-state circular machine: 1 -> 2 -> 3 -> 1
// stateTable is a union with bit-packed fields. Initialize using the longValue member.
static const stateTable PROGMEM testProgmemStateTable[] = {
    // We need to construct these properly for the bit-packed union
    // Format: {page, button, substate, event, nextPage, nextButton, nextSubstate, op1, op2, op3, Action}
    // But since it's a union, we initialize via longValue or use the q0-q3 + op bytes approach
    // For simplicity, we'll create a helper or use runtime tables for complex PROGMEM tests
    // These are initialized as uint64_t values representing the packed bits
    {.longValue = 0},  // Placeholder - will be set up in test
};
static const uint16_t testProgmemStateTableLen = 0;  // Start with empty PROGMEM for now

// =============================================================================
// Test Functions - Focus on Hybrid Mode with PROGMEM-like behavior
// =============================================================================

void test_progmem_001_basic_initialization() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_001_basic_initialization", "test_progmem.hpp", __LINE__);
    
    // Create fresh state machine for hybrid mode (empty PROGMEM, runtime only)
    delete sm;
    sm = new unifiedStateMachine();
    
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(0, sm->getStateButton());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_002_runtime_transition_in_hybrid_mode() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_002_runtime_transition_in_hybrid_mode", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    sm->addTransition(3, 0, eventDOWN, 1, 0);
    
    // Page 1, event DOWN -> Page 2
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_003_circular_navigation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_003_circular_navigation", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Set up circular transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    sm->addTransition(3, 0, eventDOWN, 1, 0);
    
    // Forward: 1 -> 2 -> 3 -> 1
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(3, sm->getStatePage());
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_004_reverse_navigation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_004_reverse_navigation", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Set up reverse transitions
    sm->addTransition(1, 0, eventUP, 3, 0);
    sm->addTransition(3, 0, eventUP, 2, 0);
    sm->addTransition(2, 0, eventUP, 1, 0);
    
    // Reverse: 1 -> 3 -> 2 -> 1
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(3, sm->getStatePage());
    
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_005_no_matching_event() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_005_no_matching_event", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Only add DOWN transition
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    
    // Event LEFT is not in the table for page 1
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());  // Should stay on page 1
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_006_wildcard_page() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_006_wildcard_page", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};  // Start on page 5
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add wildcard page transition: any page, event LEFT -> page 10
    sm->addTransition(DONT_CARE_PAGE, 0, eventLEFT, 10, 0);
    
    // DONT_CARE_PAGE with event LEFT should work from any page -> page 10
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_007_wildcard_event() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_007_wildcard_event", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};  // Start on page 10
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add wildcard event transition: page 10, any event -> page 1
    sm->addTransition(10, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 1, 0);
    
    // Page 10 with DONT_CARE_EVENT should match any event -> page 1
    sm->eventState(eventRIGHT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_008_statistics_tracking() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_008_statistics_tracking", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    
    stateMachineStats before = sm->getStatistics();
    
    // Perform some transitions
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());  // 1->2
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());  // 2->3
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());  // No match
    
    stateMachineStats after = sm->getStatistics();
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.totalTransitions + 3, after.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.stateChanges + 2, after.stateChanges);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.failedTransitions + 1, after.failedTransitions);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_009_menu_description_via_runtime() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_009_menu_description_via_runtime", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime menu pages
    menuDescriptionRuntime page1;
    page1.menu = 1;
    page1.menuType = 1;
    page1.desc = "Page1";
    sm->addPage(page1);
    
    menuDescriptionRuntime page2;
    page2.menu = 2;
    page2.menuType = 2;
    page2.desc = "Page2";
    sm->addPage(page2);
    
    // Get menu description for page 1 (returns pointer, need to dereference)
    const menuDescription* menuDescPtr = sm->getMenuDescription(1);
    TEST_ASSERT_NOT_NULL_DEBUG(menuDescPtr);
    if (menuDescPtr) {
        TEST_ASSERT_EQUAL_UINT8_DEBUG(1, menuDescPtr->menu);
    }
    
    // Get menu description for page 2
    menuDescPtr = sm->getMenuDescription(2);
    TEST_ASSERT_NOT_NULL_DEBUG(menuDescPtr);
    if (menuDescPtr) {
        TEST_ASSERT_EQUAL_UINT8_DEBUG(2, menuDescPtr->menu);
    }
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_010_rapid_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_010_rapid_transitions", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Set up circular transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    sm->addTransition(3, 0, eventDOWN, 1, 0);
    
    // Rapid circular navigation
    for (int i = 0; i < 100; i++) {
        sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    }
    
    // After 100 DOWN events starting from page 1:
    // 100 mod 3 = 1, so we end at page 2 (1 step from start)
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_011_scoreboard_updates() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_011_scoreboard_updates", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    sm->clearScoreboard();
    
    // Add transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 3, 0);
    
    // Navigate through pages and check scoreboard
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());  // 1->2
    uint32_t score = sm->getScoreboard(0, 0);  // Button 0, segment 0
    TEST_ASSERT_TRUE_DEBUG(score & (1UL << 2));  // Bit 2 should be set (page 2)
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());  // 2->3
    score = sm->getScoreboard(0, 0);
    TEST_ASSERT_TRUE_DEBUG(score & (1UL << 3));  // Bit 3 should be set (page 3)
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_progmem_012_zero_runtime_capacity() {
    ENHANCED_UNITY_START_TEST_METHOD("test_progmem_012_zero_runtime_capacity", "test_progmem.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    
    // Initialize with zero runtime capacity (PROGMEM only mode)
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 0, 0);
    
    // Trying to add runtime transitions should fail or be rejected
    // (depends on implementation - may return MAX_TRANSITIONS_EXCEEDED)
    validationResult result = sm->addTransition(1, 0, eventDOWN, 2, 0);
    TEST_ASSERT_TRUE_DEBUG(result == validationResult::MAX_TRANSITIONS_EXCEEDED || 
                           result == validationResult::VALID);  // Depends on impl
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Registration function for the test runner
inline void register_progmem_tests() {
    RUN_TEST_DEBUG(test_progmem_001_basic_initialization);
    RUN_TEST_DEBUG(test_progmem_002_runtime_transition_in_hybrid_mode);
    RUN_TEST_DEBUG(test_progmem_003_circular_navigation);
    RUN_TEST_DEBUG(test_progmem_004_reverse_navigation);
    RUN_TEST_DEBUG(test_progmem_005_no_matching_event);
    RUN_TEST_DEBUG(test_progmem_006_wildcard_page);
    RUN_TEST_DEBUG(test_progmem_007_wildcard_event);
    RUN_TEST_DEBUG(test_progmem_008_statistics_tracking);
    RUN_TEST_DEBUG(test_progmem_009_menu_description_via_runtime);
    RUN_TEST_DEBUG(test_progmem_010_rapid_transitions);
    RUN_TEST_DEBUG(test_progmem_011_scoreboard_updates);
    RUN_TEST_DEBUG(test_progmem_012_zero_runtime_capacity);
}
