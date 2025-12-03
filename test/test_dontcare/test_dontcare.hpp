#ifdef ARDUINO
    #include <Arduino.h>
#endif

#define BUILDING_TEST_RUNNER_BUNDLE 1
#include "../test_common.hpp"
#include <enhanced_unity.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

// When this file is compiled standalone (not via the runner include), emit nothing
#ifndef BUILDING_TEST_RUNNER_BUNDLE
// Intentionally empty when not bundled by the runner
#else

// =============================================================================
// DONTCARE / WILDCARD MATCHING TESTS
// Tests for DONT_CARE_PAGE, DONT_CARE_BUTTON, DONT_CARE_EVENT wildcards
// =============================================================================

// Test DONT_CARE_PAGE matches any page
void test_dontcare_page_matches_page_0() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_page_matches_page_0", "test_dontcare.hpp", __LINE__);
    sm->putPage(0);
    sm->putButton(0);
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_page_matches_page_50() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_page_matches_page_50", "test_dontcare.hpp", __LINE__);
    sm->putPage(50);
    sm->putButton(0);
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_page_matches_page_126() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_page_matches_page_126", "test_dontcare.hpp", __LINE__);
    sm->putPage(126);  // DONT_CARE_PAGE - 1
    sm->putButton(0);
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test DONT_CARE_BUTTON matches any button
void test_dontcare_button_matches_button_0() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_button_matches_button_0", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, DONT_CARE_BUTTON, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_button_matches_button_3() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_button_matches_button_3", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(3);
    sm->addTransition(1, DONT_CARE_BUTTON, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_button_matches_button_5() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_button_matches_button_5", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(5);
    sm->addTransition(1, DONT_CARE_BUTTON, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test DONT_CARE_EVENT matches any event
void test_dontcare_event_matches_eventDOWN() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_event_matches_eventDOWN", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_event_matches_eventRIGHT() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_event_matches_eventRIGHT", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventRIGHT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_event_matches_eventLEFT() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_event_matches_eventLEFT", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_event_matches_eventUP() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_event_matches_eventUP", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test combinations of DONT_CARE values
void test_dontcare_page_and_button() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_page_and_button", "test_dontcare.hpp", __LINE__);
    sm->putPage(25);
    sm->putButton(3);
    sm->addTransition(DONT_CARE_PAGE, DONT_CARE_BUTTON, eventDOWN, 99, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_page_and_event() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_page_and_event", "test_dontcare.hpp", __LINE__);
    sm->putPage(42);
    sm->putButton(0);
    sm->addTransition(DONT_CARE_PAGE, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_button_and_event() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_button_and_event", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(4);
    sm->addTransition(1, DONT_CARE_BUTTON, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventRIGHT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_dontcare_all_wildcards() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_all_wildcards", "test_dontcare.hpp", __LINE__);
    sm->putPage(77);
    sm->putButton(2);
    sm->addTransition(DONT_CARE_PAGE, DONT_CARE_BUTTON, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    sm->eventState(eventNONE, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test that specific transitions take priority over wildcards
// Note: Requires wildcard duplicate detection to be enabled
void test_specific_page_before_wildcard() {
    ENHANCED_UNITY_START_TEST_METHOD("test_specific_page_before_wildcard", "test_dontcare.hpp", __LINE__);
    sm->enableWildcardDuplicateDetection(true);  // Enable for this test
    sm->putPage(5);
    sm->putButton(0);
    
    // Add specific transition first
    sm->addTransition(5, 0, eventDOWN, 10, 0);
    // Wildcard transition second - should be rejected as duplicate
    validationResult result = sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 99, 0);
    
    // The wildcard should be rejected because it conflicts with specific
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::DUPLICATE_TRANSITION), static_cast<uint8_t>(result));
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage()); // Specific wins
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_specific_button_before_wildcard() {
    ENHANCED_UNITY_START_TEST_METHOD("test_specific_button_before_wildcard", "test_dontcare.hpp", __LINE__);
    sm->enableWildcardDuplicateDetection(true);  // Enable for this test
    sm->putPage(1);
    sm->putButton(2);
    
    // Add specific transition first
    sm->addTransition(1, 2, eventDOWN, 10, 0);
    // Wildcard transition second - should be rejected as duplicate
    validationResult result = sm->addTransition(1, DONT_CARE_BUTTON, eventDOWN, 99, 0);
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::DUPLICATE_TRANSITION), static_cast<uint8_t>(result));
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage()); // Specific wins
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_specific_event_before_wildcard() {
    ENHANCED_UNITY_START_TEST_METHOD("test_specific_event_before_wildcard", "test_dontcare.hpp", __LINE__);
    sm->enableWildcardDuplicateDetection(true);  // Enable for this test
    sm->putPage(1);
    sm->putButton(0);
    
    // Add specific transition first
    sm->addTransition(1, 0, eventDOWN, 10, 0);
    // Wildcard transition second - should be rejected as duplicate
    validationResult result = sm->addTransition(1, 0, static_cast<EVENT_t>(DONT_CARE_EVENT), 99, 0);
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::DUPLICATE_TRANSITION), static_cast<uint8_t>(result));
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage()); // Specific wins
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test wildcard doesn't match when specific transition exists for different button
void test_wildcard_page_different_buttons() {
    ENHANCED_UNITY_START_TEST_METHOD("test_wildcard_page_different_buttons", "test_dontcare.hpp", __LINE__);
    sm->putPage(5);
    sm->putButton(1);
    
    // Wildcard page but specific button 0
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 10, 0);
    // Specific button 1 - different button, should be allowed
    sm->addTransition(DONT_CARE_PAGE, 1, eventDOWN, 20, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(20, sm->getStatePage()); // Button 1 transition
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test multiple wildcards with different events
void test_multiple_wildcard_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_multiple_wildcard_transitions", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // Different events with wildcard pages
    sm->addTransition(DONT_CARE_PAGE, 0, eventDOWN, 10, 0);
    sm->addTransition(DONT_CARE_PAGE, 0, eventRIGHT, 20, 0);
    sm->addTransition(DONT_CARE_PAGE, 0, eventLEFT, 30, 0);
    
    sm->eventState(eventRIGHT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(20, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test DONT_CARE in nextPage (should be valid but unusual)
void test_dontcare_in_next_page() {
    ENHANCED_UNITY_START_TEST_METHOD("test_dontcare_in_next_page", "test_dontcare.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    
    // This is unusual but should be allowed - next page is DONT_CARE_PAGE (127)
    sm->addTransition(1, 0, eventDOWN, DONT_CARE_PAGE, 0);
    
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(DONT_CARE_PAGE, sm->getStatePage());
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Test stress: many wildcard transitions
void test_stress_many_wildcard_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stress_many_wildcard_transitions", "test_dontcare.hpp", __LINE__);
    
    // Add wildcard transitions for different buttons
    for (uint8_t btn = 0; btn < 6; btn++) {
        sm->addTransition(DONT_CARE_PAGE, btn, eventDOWN, 10 + btn, 0);
    }
    
    // Test each button
    for (uint8_t btn = 0; btn < 6; btn++) {
        sm->putPage(btn * 10);  // Different pages
        sm->putButton(btn);
        sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
        TEST_ASSERT_EQUAL_UINT8_DEBUG(10 + btn, sm->getStatePage());
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Expose registration function for shared runner
void register_dontcare_tests() {
    RUN_TEST_DEBUG(test_dontcare_page_matches_page_0);
    RUN_TEST_DEBUG(test_dontcare_page_matches_page_50);
    RUN_TEST_DEBUG(test_dontcare_page_matches_page_126);
    RUN_TEST_DEBUG(test_dontcare_button_matches_button_0);
    RUN_TEST_DEBUG(test_dontcare_button_matches_button_3);
    RUN_TEST_DEBUG(test_dontcare_button_matches_button_5);
    RUN_TEST_DEBUG(test_dontcare_event_matches_eventDOWN);
    RUN_TEST_DEBUG(test_dontcare_event_matches_eventRIGHT);
    RUN_TEST_DEBUG(test_dontcare_event_matches_eventLEFT);
    RUN_TEST_DEBUG(test_dontcare_event_matches_eventUP);
    RUN_TEST_DEBUG(test_dontcare_page_and_button);
    RUN_TEST_DEBUG(test_dontcare_page_and_event);
    RUN_TEST_DEBUG(test_dontcare_button_and_event);
    RUN_TEST_DEBUG(test_dontcare_all_wildcards);
    RUN_TEST_DEBUG(test_specific_page_before_wildcard);
    RUN_TEST_DEBUG(test_specific_button_before_wildcard);
    RUN_TEST_DEBUG(test_specific_event_before_wildcard);
    RUN_TEST_DEBUG(test_wildcard_page_different_buttons);
    RUN_TEST_DEBUG(test_multiple_wildcard_transitions);
    RUN_TEST_DEBUG(test_dontcare_in_next_page);
    RUN_TEST_DEBUG(test_stress_many_wildcard_transitions);
}

#endif // BUILDING_TEST_RUNNER_BUNDLE


