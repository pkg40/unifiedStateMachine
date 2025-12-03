#pragma once
#ifdef ARDUINO
    #include <Arduino.h>
#endif
#include "../test_common.hpp"
#include <enhanced_unity.hpp>

// External declaration for enhanced Unity failure counter
extern int _enhancedUnityFailureCount;

// STATISTICS AND SCOREBOARD TESTS
// All test functions use extern unifiedStateMachine* sm from test_common.hpp

// Define scoreboard constants if not already defined
#ifndef STATEMACHINE_SCOREBOARD_NUM_SEGMENTS
    #define STATEMACHINE_SCOREBOARD_NUM_SEGMENTS 4
#endif
#ifndef STATEMACHINE_SCOREBOARD_SEGMENT_SIZE
    #define STATEMACHINE_SCOREBOARD_SEGMENT_SIZE 32
#endif

// Helper macro for simpler eventState calls
#define SM_EVENT(e) sm->eventState(static_cast<EVENT_t>(e), -1, sm->getStatePage(), sm->getStateButton())

void test_stats_001_statistics_tracking() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_001_statistics_tracking", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    stateMachineStats initialStats = sm->getStatistics();
    SM_EVENT(1);
    stateMachineStats afterStats = sm->getStatistics();
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initialStats.totalTransitions + 1, afterStats.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initialStats.stateChanges + 1, afterStats.stateChanges);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_002_failed_transition_statistics() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_002_failed_transition_statistics", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    stateMachineStats initialStats = sm->getStatistics();
    SM_EVENT(99);  // Non-matching event
    stateMachineStats afterStats = sm->getStatistics();
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initialStats.failedTransitions + 1, afterStats.failedTransitions);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_003_action_execution_stats() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_003_action_execution_stats", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    stateMachineStats before = sm->getStatistics();
    SM_EVENT(1);
    stateMachineStats after = sm->getStatistics();
    TEST_ASSERT_GREATER_THAN_DEBUG(before.actionExecutions - 1, after.actionExecutions);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_004_statistics_accumulation() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_004_statistics_accumulation", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(2), 1, 0);
    stateMachineStats initial = sm->getStatistics();
    for (int i = 0; i < 10; i++) {
        if (sm->getStatePage() == 1) {
            SM_EVENT(1);
        } else {
            SM_EVENT(2);
        }
    }
    stateMachineStats final_stats = sm->getStatistics();
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initial.totalTransitions + 10, final_stats.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(initial.stateChanges + 10, final_stats.stateChanges);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_005_scoreboard_functionality() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_005_scoreboard_functionality", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->setScoreboard(100, 0, 1);  // button 0, segment 1
    sm->setScoreboard(200, 0, 2);  // button 0, segment 2
    TEST_ASSERT_EQUAL_UINT32_DEBUG(100, sm->getScoreboard(0, 1));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(200, sm->getScoreboard(0, 2));
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_006_scoreboard_updates() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_006_scoreboard_updates", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    uint32_t initialScore = sm->getScoreboard(0, 0);  // button 0, segment 0
    SM_EVENT(1);  // Should update scoreboard for page 2
    uint32_t afterScore = sm->getScoreboard(0, 0);
    TEST_ASSERT_GREATER_THAN_DEBUG(initialScore, afterScore);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_007_scoreboard_boundaries() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_007_scoreboard_boundaries", "test_statistics.hpp", __LINE__);
    sm->setScoreboard(0xFFFFFFFF, 0, 0);  // button 0, segment 0
    sm->setScoreboard(0, 0, 1);  // button 0, segment 1
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0xFFFFFFFF, sm->getScoreboard(0, 0));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0, sm->getScoreboard(0, 1));
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_008_multi_state_scoreboard() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_008_multi_state_scoreboard", "test_statistics.hpp", __LINE__);
    sm->putPage(0);
    for (uint8_t i = 0; i < STATEMACHINE_SCOREBOARD_NUM_SEGMENTS; i++) {
        sm->setScoreboard(i * 10, 0, i);  // button 0, segment i
    }
    for (uint8_t i = 0; i < STATEMACHINE_SCOREBOARD_NUM_SEGMENTS; i++) {
        TEST_ASSERT_EQUAL_UINT32_DEBUG(i * 10, sm->getScoreboard(0, i));
    }
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_009_scoreboard_overflow_protection() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_009_scoreboard_overflow_protection", "test_statistics.hpp", __LINE__);
    sm->setScoreboard(0xFFFFFFFE, 0, 0);  // button 0, segment 0
    sm->putPage(0);
    sm->putButton(0);
    sm->addTransition(0, 0, static_cast<EVENT_t>(1), 1, 0);
    SM_EVENT(1);
    uint32_t score = sm->getScoreboard(0, 0);  // button 0, segment 0
    TEST_ASSERT_GREATER_THAN_DEBUG(0xFFFFFFFD, score);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_010_performance_timing() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_010_performance_timing", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(2), 1, 0);
    uint32_t start = micros();
    for (int i = 0; i < 100; i++) {
        if (sm->getStatePage() == 1) {
            SM_EVENT(1);
        } else {
            SM_EVENT(2);
        }
    }
    uint32_t elapsed = micros() - start;
    TEST_ASSERT_LESS_THAN_DEBUG(100000, elapsed);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_011_statistics_consistency() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_011_statistics_consistency", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(2), 1, 0);
    for (int i = 0; i < 20; i++) {
        if (sm->getStatePage() == 1) {
            SM_EVENT(1);
        } else {
            SM_EVENT(2);
        }
    }
    stateMachineStats stats = sm->getStatistics();
    TEST_ASSERT_LE_UINT32_DEBUG(stats.totalTransitions, stats.stateChanges + stats.failedTransitions);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_012_statistics_error_tracking() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_012_statistics_error_tracking", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    stateMachineStats before = sm->getStatistics();
    SM_EVENT(1);   // Valid transition
    SM_EVENT(99);  // Invalid
    SM_EVENT(88);  // Invalid
    SM_EVENT(77);  // Invalid
    stateMachineStats after = sm->getStatistics();
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.totalTransitions + 4, after.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.stateChanges + 1, after.stateChanges);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.failedTransitions + 3, after.failedTransitions);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_013_performance_stress() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_013_performance_stress", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->putButton(0);
    sm->addTransition(1, 0, static_cast<EVENT_t>(1), 2, 0);
    sm->addTransition(2, 0, static_cast<EVENT_t>(2), 1, 0);
    uint32_t startTime = millis();
    for (int i = 0; i < 1000; i++) {
        if (sm->getStatePage() == 1) {
            SM_EVENT(1);
        } else {
            SM_EVENT(2);
        }
    }
    uint32_t elapsed = millis() - startTime;
    TEST_ASSERT_LESS_THAN_DEBUG(500, elapsed);
    stateMachineStats stats = sm->getStatistics();
    TEST_ASSERT_GE_UINT32_DEBUG(1000, stats.totalTransitions);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_014_scoreboard_array_bounds() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_014_scoreboard_array_bounds", "test_statistics.hpp", __LINE__);
    for (int i = 0; i < 4; i++) {
        sm->setScoreboard(i * 100, 0, i);  // button 0, segment i
        TEST_ASSERT_EQUAL_UINT32_DEBUG(i * 100, sm->getScoreboard(0, i));
    }
    // Out of bounds access should return 0
    uint32_t score = sm->getScoreboard(10);  // Invalid segment
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0, score);
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_015_scoreboard_reset_behavior() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_015_scoreboard_reset_behavior", "test_statistics.hpp", __LINE__);
    sm->putPage(1);
    sm->setScoreboard(500, 0, 1);  // button 0, segment 1
    sm->setScoreboard(600, 0, 2);  // button 0, segment 2
    TEST_ASSERT_EQUAL_UINT32_DEBUG(500, sm->getScoreboard(0, 1));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(600, sm->getScoreboard(0, 2));
    sm->setScoreboard(0, 0, 1);  // button 0, segment 1
    sm->setScoreboard(0, 0, 2);  // button 0, segment 2
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0, sm->getScoreboard(0, 1));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0, sm->getScoreboard(0, 2));
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_016_scoreboard_multi_instance() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_016_scoreboard_multi_instance", "test_statistics.hpp", __LINE__);
    unifiedStateMachine* sm2 = new unifiedStateMachine();
    sm2->InitRuntime({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, 64, 32);
    sm->setScoreboard(100, 0, 1);  // button 0, segment 1
    sm2->setScoreboard(200, 0, 1);  // button 0, segment 1
    TEST_ASSERT_EQUAL_UINT32_DEBUG(100, sm->getScoreboard(0, 1));
    TEST_ASSERT_EQUAL_UINT32_DEBUG(200, sm2->getScoreboard(0, 1));
    delete sm2;
    ENHANCED_UNITY_END_TEST_METHOD();
}

void test_stats_017_statistics_and_scoreboard_integration() {
    ENHANCED_UNITY_START_TEST_METHOD("test_stats_017_statistics_and_scoreboard_integration", "test_statistics.hpp", __LINE__);
    sm->putPage(32);
    sm->putButton(0);
    sm->addTransition(32, 0, static_cast<EVENT_t>(1), 64, 0);
    sm->addTransition(64, 0, static_cast<EVENT_t>(2), 32, 0);
    sm->setScoreboard(0x1000, 0, 1);  // button 0, segment 1
    sm->setScoreboard(0x2000, 0, 2);  // button 0, segment 2
    
    stateMachineStats before = sm->getStatistics();
    uint32_t score1_before = sm->getScoreboard(0, 1);
    uint32_t score2_before = sm->getScoreboard(0, 2);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0x1000, score1_before);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0x2000, score2_before);
    TEST_ASSERT_EQUAL_UINT8_DEBUG(32, sm->getStatePage());
    SM_EVENT(1);  // 32->64
    TEST_ASSERT_EQUAL_UINT8_DEBUG(64, sm->getStatePage());
    SM_EVENT(2);  // 64->32
    TEST_ASSERT_EQUAL_UINT8_DEBUG(32, sm->getStatePage());
    
    stateMachineStats after = sm->getStatistics();
    uint32_t score1_after = sm->getScoreboard(0, 1);
    uint32_t score2_after = sm->getScoreboard(0, 2);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(before.totalTransitions + 2, after.totalTransitions);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0x1001, score1_after);
    TEST_ASSERT_EQUAL_UINT32_DEBUG(0x2001, score2_after);
    ENHANCED_UNITY_END_TEST_METHOD();
}

// Registration function for the test runner
inline void register_statistics_tests() {
    RUN_TEST_DEBUG(test_stats_001_statistics_tracking);
    RUN_TEST_DEBUG(test_stats_002_failed_transition_statistics);
    RUN_TEST_DEBUG(test_stats_003_action_execution_stats);
    RUN_TEST_DEBUG(test_stats_004_statistics_accumulation);
    RUN_TEST_DEBUG(test_stats_005_scoreboard_functionality);
    RUN_TEST_DEBUG(test_stats_006_scoreboard_updates);
    RUN_TEST_DEBUG(test_stats_007_scoreboard_boundaries);
    RUN_TEST_DEBUG(test_stats_008_multi_state_scoreboard);
    RUN_TEST_DEBUG(test_stats_009_scoreboard_overflow_protection);
    RUN_TEST_DEBUG(test_stats_010_performance_timing);
    RUN_TEST_DEBUG(test_stats_011_statistics_consistency);
    RUN_TEST_DEBUG(test_stats_012_statistics_error_tracking);
    RUN_TEST_DEBUG(test_stats_013_performance_stress);
    RUN_TEST_DEBUG(test_stats_014_scoreboard_array_bounds);
    RUN_TEST_DEBUG(test_stats_015_scoreboard_reset_behavior);
    RUN_TEST_DEBUG(test_stats_016_scoreboard_multi_instance);
    RUN_TEST_DEBUG(test_stats_017_statistics_and_scoreboard_integration);
}
