#pragma once

// Shared test common header for unifiedStateMachine tests
#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include <cstdint>
    #include <cstddef>
    #include <cstdio>
    #include <cstring>
#endif

#include <unity.h>
#include "../src/unifiedStateMachine.hpp"

// External declaration for the shared test state machine
extern unifiedStateMachine* sm;

// Shared deterministic PRNG for tests. Defined inline to avoid multiple-definition
// when header is included into the single test TU.
static inline uint32_t getRandomNumber() {
    static uint32_t seed = 12345u;
    seed = (seed >> 1) ^ (-(seed & 1) & 0xD0000001u);
    return seed;
}

static inline uint8_t getRandomPage() { return static_cast<uint8_t>(getRandomNumber() % SM_MAX_PAGES); }
static inline uint8_t getRandomButton() { return static_cast<uint8_t>(getRandomNumber() % SM_MAX_BUTTONS); }
static inline uint8_t getRandomEvent() { return static_cast<uint8_t>(getRandomNumber() % SM_MAX_EVENTS); }

// Helper function to add dummy page definitions for testing
static inline void addDummyPagesForTesting(unifiedStateMachine* sm, uint8_t maxPage = 10) {
    for (uint8_t page = 0; page <= maxPage; page++) {
        menuDescriptionRuntime menu;
        menu.menu = page;
        menu.menuType = 1;  // ONExONE type
        menu.desc = "TestPage";
        for (int i = 0; i < 6; i++) {
            menu.buttonDesc[i].icon = "";
            menu.buttonDesc[i].string = "";
            menu.buttonDesc[i].eeAddress = 0;
        }
        sm->addPage(menu);
    }
}

// Alias for backward compatibility
static inline void addDummyStatesForTesting(unifiedStateMachine* sm, uint8_t maxPage = 10) {
    addDummyPagesForTesting(sm, maxPage);
}

// Shared Unity setUp/tearDown will be defined in the runner TU
void setUp();
void tearDown();

// Limits for test compatibility
#define STATEMACHINE_MAX_PAGES SM_MAX_PAGES
#define STATEMACHINE_MAX_BUTTONS SM_MAX_BUTTONS
#define STATEMACHINE_MAX_EVENTS SM_MAX_EVENTS


