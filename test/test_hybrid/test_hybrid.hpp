#pragma once
#ifdef ARDUINO
    #include <Arduino.h>
#endif
#include "../test_common.hpp"
#include <enhanced_unity.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

// =============================================================================
// HYBRID TABLE TESTS (PROGMEM + RUNTIME)
// Tests for state machines with both compile-time and runtime tables
// =============================================================================

// Helper macro for simpler eventState calls
#define SM_EVENT(e) sm->eventState(static_cast<EVENT_t>(e), -1, sm->getStatePage(), sm->getStateButton())

// =============================================================================
// Test Functions
// =============================================================================

void test_hybrid_001_basic_hybrid_initialization() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_001_basic_hybrid_initialization", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(0, sm->getStateButton());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_002_add_runtime_transition() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_002_add_runtime_transition", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add a runtime transition: Page 1, event UP -> Page 3
    validationResult result = sm->addTransition(1, 0, eventUP, 3, 0);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::VALID), static_cast<uint8_t>(result));
    
    // Runtime transition should work
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(3, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_003_multiple_runtime_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_003_multiple_runtime_transitions", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add multiple runtime transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);   // Page 1, DOWN -> Page 2
    sm->addTransition(2, 0, eventDOWN, 1, 0);   // Page 2, DOWN -> Page 1
    sm->addTransition(1, 0, eventUP, 5, 0);     // Page 1, UP -> Page 5
    sm->addTransition(5, 0, eventUP, 1, 0);     // Page 5, UP -> Page 1
    sm->addTransition(1, 0, eventLEFT, 10, 0);  // Page 1, LEFT -> Page 10
    
    // Test transition: Page 1, DOWN -> Page 2
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(2, sm->getStatePage());
    
    // Go back to page 1
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    
    // Test transition: Page 1, UP -> Page 5
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(5, sm->getStatePage());
    
    // Test transition: Page 5, UP -> Page 1
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());
    
    // Test transition: Page 1, LEFT -> Page 10
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(10, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_004_runtime_menu_pages() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_004_runtime_menu_pages", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime menu page
    menuDescriptionRuntime runtimeMenu;
    runtimeMenu.menu = 1;
    runtimeMenu.menuType = 2;
    runtimeMenu.desc = "RuntimePage1";
    runtimeMenu.buttonDesc[0].string = "RuntimeBtn0";
    
    validationResult result = sm->addPage(runtimeMenu);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::VALID), static_cast<uint8_t>(result));
    
    // Get menu description - should return runtime version
    const menuDescription* menuDescPtr = sm->getMenuDescription(1);
    TEST_ASSERT_NOT_NULL_DEBUG(menuDescPtr);
    if (menuDescPtr) {
        TEST_ASSERT_EQUAL_UINT8_DEBUG(1, menuDescPtr->menu);
        TEST_ASSERT_EQUAL_UINT8_DEBUG(2, menuDescPtr->menuType);
    }
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_005_add_new_runtime_page() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_005_add_new_runtime_page", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add a completely new runtime page (page 50)
    menuDescriptionRuntime newPage;
    newPage.menu = 50;
    newPage.menuType = 3;
    newPage.desc = "NewRuntimePage";
    
    validationResult result = sm->addPage(newPage);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(static_cast<uint8_t>(validationResult::VALID), static_cast<uint8_t>(result));
    
    // Add transition to the new page
    sm->addTransition(1, 0, eventRIGHT, 50, 0);
    
    // Navigate to the new page
    sm->eventState(eventRIGHT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(50, sm->getStatePage());
    
    // Verify the menu description
    const menuDescription* menuDescPtr = sm->getMenuDescription(50);
    TEST_ASSERT_NOT_NULL_DEBUG(menuDescPtr);
    if (menuDescPtr) {
        TEST_ASSERT_EQUAL_UINT8_DEBUG(50, menuDescPtr->menu);
        TEST_ASSERT_EQUAL_UINT8_DEBUG(3, menuDescPtr->menuType);
    }
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_006_statistics_tracking() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_006_statistics_tracking", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 1, 0);
    sm->addTransition(1, 0, eventUP, 5, 0);
    
    stateMachineStats before = sm->getStatistics();
    
    // Perform transitions
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());  // 1->2
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());  // 2->1
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());    // 1->5
    
    stateMachineStats after = sm->getStatistics();
    
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.totalTransitions + 3, after.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.stateChanges + 3, after.stateChanges);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_007_scoreboard_tracking() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_007_scoreboard_tracking", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    sm->clearScoreboard();
    
    // Add runtime transition to page 5
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 1, 0);
    sm->addTransition(1, 0, eventUP, 5, 0);
    
    // Transition: 1->2
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    uint32_t score = sm->getScoreboard(0, 0);
    TEST_ASSERT_TRUE_DEBUG(score & (1UL << 2));  // Bit 2 set (page 2)
    
    // Back to 1
    sm->eventState(eventDOWN, -1, sm->getStatePage(), sm->getStateButton());
    score = sm->getScoreboard(0, 0);
    TEST_ASSERT_TRUE_DEBUG(score & (1UL << 1));  // Bit 1 set (page 1)
    
    // Transition: 1->5
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    score = sm->getScoreboard(0, 0);
    TEST_ASSERT_TRUE_DEBUG(score & (1UL << 5));  // Bit 5 set (page 5)
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_008_persistence_json_export() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_008_persistence_json_export", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime transitions
    sm->addTransition(1, 0, eventUP, 5, 0);
    sm->addTransition(5, 0, eventUP, 1, 0);
    
    // Export to JSON (should only include runtime transitions)
    String json = sm->tablesToJson();
    
    // JSON should not be empty
    TEST_ASSERT_TRUE_DEBUG(json.length() > 0);
    
    // JSON should contain the runtime transitions (page 5)
    TEST_ASSERT_TRUE_DEBUG(json.indexOf("5") >= 0);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_009_clear_runtime_tables() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_009_clear_runtime_tables", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime transition
    sm->addTransition(1, 0, eventUP, 5, 0);
    
    // Verify runtime transition works
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(5, sm->getStatePage());
    
    // Go back and clear runtime tables
    sm->putPage(1);
    sm->clearRuntimeTables();
    
    // Runtime transition should no longer work
    sm->eventState(eventUP, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(1, sm->getStatePage());  // Should stay on page 1
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_010_large_runtime_table() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_010_large_runtime_table", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 64, 32);  // Larger runtime capacity
    
    // Add many runtime transitions
    int successCount = 0;
    for (int i = 0; i < 30; i++) {
        validationResult result = sm->addTransition(
            static_cast<uint8_t>(i % 10 + 10),  // Pages 10-19
            0,
            static_cast<EVENT_t>(i % 5),        // Events 0-4
            static_cast<uint8_t>((i + 1) % 10 + 10),  // Next pages 10-19
            0
        );
        if (result == validationResult::VALID) {
            successCount++;
        }
    }
    
    // Should have added at least some transitions
    TEST_ASSERT_GREATER_THAN_DEBUG(10, successCount);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_011_mixed_wildcard_transitions() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_011_mixed_wildcard_transitions", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 32, 16);
    
    // Add runtime wildcard transition: any page, event LEFT -> page 99
    sm->addTransition(DONT_CARE_PAGE, 0, eventLEFT, 99, 0);
    
    // From page 1, LEFT should go to 99 (runtime wildcard)
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    
    // From page 99, LEFT should also go to 99 (wildcard matches any page)
    sm->eventState(eventLEFT, -1, sm->getStatePage(), sm->getStateButton());
    TEST_ASSERT_EQUAL_UINT8_DEBUG(99, sm->getStatePage());
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_hybrid_012_stress_test() {
    ENHANCED_UNITY_START_TEST_METHOD("test_hybrid_012_stress_test", "test_hybrid.hpp", __LINE__);
    
    delete sm;
    sm = new unifiedStateMachine();
    state initialState = {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    sm->InitHybrid(initialState, nullptr, 0, nullptr, 0, 64, 32);
    
    // Add some runtime transitions
    sm->addTransition(1, 0, eventDOWN, 2, 0);
    sm->addTransition(2, 0, eventDOWN, 1, 0);
    sm->addTransition(1, 0, eventUP, 5, 0);
    sm->addTransition(5, 0, eventUP, 1, 0);
    sm->addTransition(2, 0, eventUP, 5, 0);
    
    uint32_t startTime = millis();
    
    // Stress test with runtime transitions
    for (int i = 0; i < 500; i++) {
        EVENT_t event = (i % 2 == 0) ? eventDOWN : eventUP;
        sm->eventState(event, -1, sm->getStatePage(), sm->getStateButton());
    }
    
    uint32_t elapsed = millis() - startTime;
    
    // Should complete in reasonable time
    TEST_ASSERT_LESS_THAN_DEBUG(1000, elapsed);
    
    // State should be valid
    uint8_t finalPage = sm->getStatePage();
    TEST_ASSERT_TRUE_DEBUG(finalPage > 0 && finalPage < DONT_CARE_PAGE);
    
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Registration function for the test runner
inline void register_hybrid_tests() {
    RUN_TEST_DEBUG(test_hybrid_001_basic_hybrid_initialization);
    RUN_TEST_DEBUG(test_hybrid_002_add_runtime_transition);
    RUN_TEST_DEBUG(test_hybrid_003_multiple_runtime_transitions);
    RUN_TEST_DEBUG(test_hybrid_004_runtime_menu_pages);
    RUN_TEST_DEBUG(test_hybrid_005_add_new_runtime_page);
    RUN_TEST_DEBUG(test_hybrid_006_statistics_tracking);
    RUN_TEST_DEBUG(test_hybrid_007_scoreboard_tracking);
    RUN_TEST_DEBUG(test_hybrid_008_persistence_json_export);
    RUN_TEST_DEBUG(test_hybrid_009_clear_runtime_tables);
    RUN_TEST_DEBUG(test_hybrid_010_large_runtime_table);
    RUN_TEST_DEBUG(test_hybrid_011_mixed_wildcard_transitions);
    RUN_TEST_DEBUG(test_hybrid_012_stress_test);
}
