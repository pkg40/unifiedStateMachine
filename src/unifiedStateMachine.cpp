/* ************************************************************************************
 * unifiedStateMachine.cpp
 ************************************************************************************
 * Copyright (c)       2016-2025 Peter K  Green            - pkg40@yahoo.com
 ************************************************************************************
 * Unified State Machine Implementation
 ************************************************************************************/
#include "unifiedStateMachine.hpp"
#include "iUnifiedStateMachine.hpp"
#include <Arduino.h>
#include <cstring>
#include <logger.hpp>
// Include baseHandler for full definition when calling methods on handler registry
// Can be disabled for unit testing with USM_NO_HANDLER_BASE define
#ifndef USM_NO_HANDLER_BASE
    #include <baseHandler.hpp>
#endif
// V6.0: Include config provider interface for table persistence
#include <interface/iConfigProvider.hpp>

// ============================================================================
// Constructor
// ============================================================================
unifiedStateMachine::unifiedStateMachine() {
    _progmemStateTable = nullptr;
    _progmemStateTableLen = 0;
    _progmemMenuTable = nullptr;
    _progmemMenuTableLen = 0;
    
    _runtimeStateTable = nullptr;
    _runtimeStateTableLen = 0;
    _runtimeStateTableCapacity = 0;
    _runtimeMenuTable = nullptr;
    _runtimeMenuTableLen = 0;
    _runtimeMenuTableCapacity = 0;
    
    _handlerRegistry = nullptr;
    _validationEnabled = true;
    _wildcardDuplicateDetection = false;  // Disabled by default for backward compatibility
    _debugModeVerbose = false;
    _index = 0;
    
    memset(_stateScoreboard, 0, sizeof(_stateScoreboard));
    _state = {0};
    _lastState = {0};
}

// ============================================================================
// Destructor - Free Runtime Tables
// ============================================================================
unifiedStateMachine::~unifiedStateMachine() {
    // Free runtime-allocated tables (allocated in InitRuntime/InitHybrid)
    // Safe to delete nullptr, so no check needed
    delete[] _runtimeStateTable;
    _runtimeStateTable = nullptr;
    _runtimeStateTableCapacity = 0;
    _runtimeStateTableLen = 0;
    
    delete[] _runtimeMenuTable;
    _runtimeMenuTable = nullptr;
    _runtimeMenuTableCapacity = 0;
    _runtimeMenuTableLen = 0;
}

// ============================================================================
// Initialization Methods
// ============================================================================
void unifiedStateMachine::Init(state initialState,
                                const stateTable* stateTable, uint16_t stateTableLen,
                                const menuDescription* menuTable, size_t menuTableLen) {
    _state = initialState;
    _lastState = initialState;
    _progmemStateTable = stateTable;
    _progmemStateTableLen = stateTableLen;
    _progmemMenuTable = menuTable;
    _progmemMenuTableLen = menuTableLen;
    
    // Runtime tables not used in this mode
    _runtimeStateTable = nullptr;
    _runtimeStateTableLen = 0;
    _runtimeStateTableCapacity = 0;
    _runtimeMenuTable = nullptr;
    _runtimeMenuTableLen = 0;
    _runtimeMenuTableCapacity = 0;
    
    if (_debugModeVerbose) {
        printState(_state, true);
    }
}

void unifiedStateMachine::InitRuntime(state initialState,
                                      size_t stateTableCapacity,
                                      size_t menuTableCapacity) {
    _state = initialState;
    _lastState = initialState;
    
    // PROGMEM tables not used in this mode
    _progmemStateTable = nullptr;
    _progmemStateTableLen = 0;
    _progmemMenuTable = nullptr;
    _progmemMenuTableLen = 0;
    
    // Allocate runtime tables with null check
    _runtimeStateTableCapacity = stateTableCapacity;
    _runtimeStateTableLen = 0;
    _runtimeStateTable = new stateTableRuntime[stateTableCapacity];
    if (!_runtimeStateTable) {
        Serial.printf("ERROR: Failed to allocate runtime state table (%d entries)\n", stateTableCapacity);
        _runtimeStateTableCapacity = 0;
        return;
    }
    // Initialize to zero
    memset(_runtimeStateTable, 0, sizeof(stateTableRuntime) * stateTableCapacity);
    
    _runtimeMenuTableCapacity = menuTableCapacity;
    _runtimeMenuTableLen = 0;
    _runtimeMenuTable = new menuDescriptionRuntime[menuTableCapacity];
    if (!_runtimeMenuTable) {
        Serial.printf("ERROR: Failed to allocate runtime menu table (%d entries)\n", menuTableCapacity);
        _runtimeMenuTableCapacity = 0;
        // Clean up state table if menu table failed
        delete[] _runtimeStateTable;
        _runtimeStateTable = nullptr;
        _runtimeStateTableCapacity = 0;
        return;
    }
    // Initialize to zero
    memset(_runtimeMenuTable, 0, sizeof(menuDescriptionRuntime) * menuTableCapacity);
    
    if (_debugModeVerbose) {
        Serial.printf("Initialized runtime tables: stateTable=%d, menuTable=%d\n",
                     stateTableCapacity, menuTableCapacity);
        printState(_state, true);
    }
}

void unifiedStateMachine::InitHybrid(state initialState,
                                     const stateTable* progmemStateTable, uint16_t progmemStateTableLen,
                                     const menuDescription* progmemMenuTable, size_t progmemMenuTableLen,
                                     size_t runtimeStateTableCapacity,
                                     size_t runtimeMenuTableCapacity) {
    _state = initialState;
    _lastState = initialState;
    
    // Set up PROGMEM tables
    _progmemStateTable = progmemStateTable;
    _progmemStateTableLen = progmemStateTableLen;
    _progmemMenuTable = progmemMenuTable;
    _progmemMenuTableLen = progmemMenuTableLen;
    
    // Allocate runtime tables with null check
    _runtimeStateTableCapacity = runtimeStateTableCapacity;
    _runtimeStateTableLen = 0;
    _runtimeStateTable = new stateTableRuntime[runtimeStateTableCapacity];
    if (!_runtimeStateTable) {
        Serial.printf("ERROR: Failed to allocate runtime state table (%d entries)\n", runtimeStateTableCapacity);
        _runtimeStateTableCapacity = 0;
        return;
    }
    // Initialize to zero
    memset(_runtimeStateTable, 0, sizeof(stateTableRuntime) * runtimeStateTableCapacity);
    
    _runtimeMenuTableCapacity = runtimeMenuTableCapacity;
    _runtimeMenuTableLen = 0;
    _runtimeMenuTable = new menuDescriptionRuntime[runtimeMenuTableCapacity];
    if (!_runtimeMenuTable) {
        Serial.printf("ERROR: Failed to allocate runtime menu table (%d entries)\n", runtimeMenuTableCapacity);
        _runtimeMenuTableCapacity = 0;
        // Clean up state table if menu table failed
        delete[] _runtimeStateTable;
        _runtimeStateTable = nullptr;
        _runtimeStateTableCapacity = 0;
        return;
    }
    // Initialize to zero
    memset(_runtimeMenuTable, 0, sizeof(menuDescriptionRuntime) * runtimeMenuTableCapacity);
    
    Serial.printf("[STATE] InitHybrid: Allocated runtime tables - stateTable=%p (%d entries), menuTable=%p (%d entries), free heap=%d\n",
                   _runtimeStateTable, runtimeStateTableCapacity,
                   _runtimeMenuTable, runtimeMenuTableCapacity,
                   ESP.getFreeHeap());
    
    if (_debugModeVerbose) {
        Serial.printf("Initialized hybrid mode: PROGMEM stateTable=%d, runtime capacity=%d\n",
                     progmemStateTableLen, runtimeStateTableCapacity);
        printState(_state, true);
    }
}

// ============================================================================
// Runtime Table Management
// ============================================================================
// Convenience methods (matching improved state machine API)
validationResult unifiedStateMachine::addTransition(const stateTableRuntime& trans) {
    return addRuntimeTransition(trans);
}

validationResult unifiedStateMachine::addPage(const menuDescriptionRuntime& menu) {
    return addRuntimeMenu(menu);
}

validationResult unifiedStateMachine::addRuntimeTransition(const stateTableRuntime& trans) {
    if (!_runtimeStateTable || _runtimeStateTableLen >= _runtimeStateTableCapacity) {
        if (_debugModeVerbose) {
            Serial.printf("ERROR: Runtime state table full (%d/%d)\n",
                         _runtimeStateTableLen, _runtimeStateTableCapacity);
        }
        _stats.validationErrors++;
        return MAX_TRANSITIONS_EXCEEDED;
    }
    
    // Validate if validation enabled
    if (_validationEnabled) {
        validationResult result = validateTransition(trans);
        if (result != VALID) {
            if (_debugModeVerbose) {
                Serial.printf("ERROR: Invalid transition: %d\n", result);
            }
            _stats.validationErrors++;
            return result;
        }
    }
    
    // Add to runtime table
    _runtimeStateTable[_runtimeStateTableLen] = trans;
    _runtimeStateTableLen++;
    
    return VALID;
}

validationResult unifiedStateMachine::addRuntimeMenu(const menuDescriptionRuntime& menu) {
    if (!_runtimeMenuTable || _runtimeMenuTableLen >= _runtimeMenuTableCapacity) {
        if (_debugModeVerbose) {
            Serial.printf("ERROR: Runtime menu table full (%d/%d)\n",
                         _runtimeMenuTableLen, _runtimeMenuTableCapacity);
        }
        _stats.validationErrors++;
        return MAX_PAGES_EXCEEDED;
    }
    
    // Validate if validation enabled
    if (_validationEnabled) {
        validationResult result = validatePage(menu.menu);
        if (result != VALID) {
            if (_debugModeVerbose) {
                Serial.printf("ERROR: Invalid menu: %d\n", result);
            }
            _stats.validationErrors++;
            return result;
        }
    }
    
    // Add to runtime table
    _runtimeMenuTable[_runtimeMenuTableLen] = menu;
    _runtimeMenuTableLen++;
    
    return VALID;
}

void unifiedStateMachine::clearRuntimeTables() {
    _runtimeStateTableLen = 0;
    _runtimeMenuTableLen = 0;
    if (_debugModeVerbose) {
        Serial.println("Runtime tables cleared");
    }
}

// ============================================================================
// State Management
// ============================================================================
void unifiedStateMachine::Reset() {
    _lastState = _state;
    // State remains unchanged - application should call putState() if needed
}

void unifiedStateMachine::putState(state newState, bool verbose) {
    _lastState = _state;
    _state = newState;
    if (verbose || _debugModeVerbose) {
        printState(_state);
    }
}

void unifiedStateMachine::putPage(uint8_t page, bool verbose) {
    _lastState.page = _state.page;
    _state.page = page;
    if (verbose || _debugModeVerbose) {
        printState(_state);
    }
}

void unifiedStateMachine::putButton(uint8_t button, bool verbose) {
    _lastState.button = _state.button;
    _state.button = button;
    if (verbose || _debugModeVerbose) {
        printState(_state);
    }
}

void unifiedStateMachine::putLastPage() {
    _lastState.page = _state.page;
}

void unifiedStateMachine::putLastButton() {
    _lastState.button = _state.button;
}

uint16_t unifiedStateMachine::forceState(uint8_t page, uint8_t button) {
    _lastState = _state;
    _state.page = page;
    _state.button = button;
    return 0xffff;  // Force full menu redraw
}

// ============================================================================
// Event Processing (Main Entry Point)
// ============================================================================
uint16_t unifiedStateMachine::eventState(EVENT_t event, int16_t index, 
                                         uint8_t page, uint8_t button,
                                         bool verbose) {
    int16_t matchIndex;
    uint16_t mask;
    
    // Count ALL event processing attempts (for compatibility with improvedStateMachine)
    _stats.totalTransitions++;
    
    if (verbose || _debugModeVerbose) {
        Serial.printf("IN - startIndex=%d, page=%d, button=%d, event=%d\n",
                     index, page, button, event);
    }
    
    // Calculate total table length (PROGMEM + runtime)
    int16_t totalTableLen = _progmemStateTableLen + _runtimeStateTableLen;
    
    // Search for matching transition
    matchIndex = searchState(_index, totalTableLen, event, verbose || _debugModeVerbose);
    
    if (matchIndex != -1) {
        _index = matchIndex;
        actionState(matchIndex, verbose || _debugModeVerbose);
        mask = updateState(matchIndex);
        // Update scoreboard with the NEW page (after updateState sets _state.page)
        scoreboardStates(_state.page);
        
        if (verbose || _debugModeVerbose) {
            Serial.printf("OUT - matchIndex=%d, page=%d, button=%d, mask=0x%04x\n",
                         matchIndex, _state.page, _state.button, mask);
        }
        return mask;
    }
    
    if (verbose || _debugModeVerbose) {
        Serial.printf("No match found for event %d\n", event);
    }
    _stats.failedTransitions++;
    return 0;
}

// ============================================================================
// Search State Table (searches PROGMEM first, then runtime)
// ============================================================================
int16_t unifiedStateMachine::searchState(int16_t startIndex, int16_t lastIndex, 
                                         EVENT_t event, bool verbose) {
    stateTable entry;
    int16_t y;
    
    if (verbose) {
        Serial.printf("  searchState: startIndex=%d, lastIndex=%d, event=%d\n",
                     startIndex, lastIndex, event);
    }
    
    // First pass: search from startIndex to end
    for (y = startIndex; y < lastIndex; y++) {
        // Check if this is PROGMEM or runtime entry
        if (y < _progmemStateTableLen) {
            // PROGMEM entry
            memcpy_P(&entry, &_progmemStateTable[y], sizeof(stateTable));
        } else {
            // Runtime entry
            int16_t runtimeIndex = y - _progmemStateTableLen;
            if (runtimeIndex < _runtimeStateTableLen) {
                // Convert runtime entry to stateTable format for comparison
            entry.page = _runtimeStateTable[runtimeIndex].page;
            entry.button = _runtimeStateTable[runtimeIndex].button;
            // substate bit set to 0 (reserved/unused)
            entry.event = _runtimeStateTable[runtimeIndex].event;
            entry.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            entry.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
            // nextSubstate bit set to 0 (reserved/unused)
            entry.op1 = _runtimeStateTable[runtimeIndex].op1;
            entry.op2 = _runtimeStateTable[runtimeIndex].op2;
            entry.op3 = _runtimeStateTable[runtimeIndex].op3;
            entry.Action = _runtimeStateTable[runtimeIndex].Action;
            } else {
                continue;  // Invalid index
            }
        }
        
        // Check for match (with DONTCARE support)
        // Note: substate matching removed - was never used
        bool pageMatch = (entry.page == DONT_CARE_PAGE || entry.page == _state.page);
        bool buttonMatch = (entry.button == DONT_CARE_BUTTON || entry.button == _state.button);
        bool eventMatch = (entry.event == DONT_CARE_EVENT || entry.event == event);
        
        if (pageMatch && buttonMatch && eventMatch) {
            if (verbose) {
                Serial.println("Matched 1st Pass");
            }
            return y;
        }
    }
    
    // Second pass: search from beginning to startIndex
    if (verbose) {
        Serial.printf("  Second pass: start=0, index=%d, event=%d\n", startIndex, event);
    }
    
    for (y = 0; y < startIndex; y++) {
        // Check if this is PROGMEM or runtime entry
        if (y < _progmemStateTableLen) {
            // PROGMEM entry
            memcpy_P(&entry, &_progmemStateTable[y], sizeof(stateTable));
        } else {
            // Runtime entry
            int16_t runtimeIndex = y - _progmemStateTableLen;
            if (runtimeIndex < _runtimeStateTableLen) {
            entry.page = _runtimeStateTable[runtimeIndex].page;
            entry.button = _runtimeStateTable[runtimeIndex].button;
            // substate bit set to 0 (reserved/unused)
            entry.event = _runtimeStateTable[runtimeIndex].event;
            entry.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            entry.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
            // nextSubstate bit set to 0 (reserved/unused)
            entry.op1 = _runtimeStateTable[runtimeIndex].op1;
            entry.op2 = _runtimeStateTable[runtimeIndex].op2;
            entry.op3 = _runtimeStateTable[runtimeIndex].op3;
            entry.Action = _runtimeStateTable[runtimeIndex].Action;
            } else {
                continue;
            }
        }
        
        // Check for match
        // Note: substate matching removed - was never used
        bool pageMatch = (entry.page == DONT_CARE_PAGE || entry.page == _state.page);
        bool buttonMatch = (entry.button == DONT_CARE_BUTTON || entry.button == _state.button);
        bool eventMatch = (entry.event == DONT_CARE_EVENT || entry.event == event);
        
        if (pageMatch && buttonMatch && eventMatch) {
            if (verbose) {
                Serial.println("Matched 2nd Pass");
            }
            return y;
        }
    }
    
    if (verbose) {
        Serial.printf("Illegal State - pg=%d, btn=%d, event=%d\n",
                     _state.page, _state.button, event);
    }
    return -1;
}

// ============================================================================
// Update State and Calculate Redraw Mask
// ============================================================================
uint16_t unifiedStateMachine::updateState(int16_t index) {
    stateTable entry;
    uint16_t mask;
    
    _lastState = _state;
    
    // Get entry (PROGMEM or runtime)
    if (index < _progmemStateTableLen) {
        memcpy_P(&entry, &_progmemStateTable[index], sizeof(stateTable));
    } else {
        int16_t runtimeIndex = index - _progmemStateTableLen;
        if (runtimeIndex < _runtimeStateTableLen) {
            entry.page = _runtimeStateTable[runtimeIndex].page;
            entry.button = _runtimeStateTable[runtimeIndex].button;
            // substate bit set to 0 (reserved/unused)
            entry.event = _runtimeStateTable[runtimeIndex].event;
            entry.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            entry.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
            // nextSubstate bit set to 0 (reserved/unused)
            entry.op1 = _runtimeStateTable[runtimeIndex].op1;
            entry.op2 = _runtimeStateTable[runtimeIndex].op2;
            entry.op3 = _runtimeStateTable[runtimeIndex].op3;
            entry.Action = _runtimeStateTable[runtimeIndex].Action;
        } else {
            return 0;  // Invalid index
        }
    }
    
    // Log the transition
    LOG_INFO(LOG_CAT_STATE, "STATE_TRANSITION: (%u,%u)→(%u,%u) via event=%u handler=%u",
             _state.page, _state.button, entry.nextPage, entry.nextButton, 
             entry.event, entry.Action);
    
    // Calculate redraw mask
    if (_state.page != entry.nextPage) {
        mask = 0xffff;  // Full redraw
    } else if (_state.button != entry.nextButton) {
        mask = (0x1 << _state.button) | (0x1 << entry.nextButton);
    } else {
        mask = 0x0;
    }
    
    // Update state
    // Note: nextSubstate bit ignored (reserved/unused)
    _state.page = entry.nextPage;
    _state.button = entry.nextButton;
    
    _stats.stateChanges++;
    return mask;
}

// ============================================================================
// Action State (Execute Handler)
// ============================================================================
void unifiedStateMachine::actionState(int16_t index, bool verbose) {
    stateTable entry;
    
    // Get entry (PROGMEM or runtime)
    if (index < _progmemStateTableLen) {
        memcpy_P(&entry, &_progmemStateTable[index], sizeof(stateTable));
    } else {
        int16_t runtimeIndex = index - _progmemStateTableLen;
        if (runtimeIndex < _runtimeStateTableLen) {
            entry.page = _runtimeStateTable[runtimeIndex].page;
            entry.button = _runtimeStateTable[runtimeIndex].button;
            // substate bit set to 0 (reserved/unused)
            entry.event = _runtimeStateTable[runtimeIndex].event;
            entry.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            entry.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
            // nextSubstate bit set to 0 (reserved/unused)
            entry.op1 = _runtimeStateTable[runtimeIndex].op1;
            entry.op2 = _runtimeStateTable[runtimeIndex].op2;
            entry.op3 = _runtimeStateTable[runtimeIndex].op3;
            entry.Action = _runtimeStateTable[runtimeIndex].Action;
        } else {
            return;  // Invalid index
        }
    }
    
    // Update state with action data
    _state.op1 = entry.op1;
    _state.op2 = entry.op2;
    _state.op3 = entry.op3;
    _state.Action = entry.Action;
    
    // NOTE: Handler execution has been REMOVED from here!
    // Handlers are now enqueued to gHandlerPacketQueue by onEvent()
    // and executed later by executeHandlers() to avoid double execution.
    // The old code was:
    //   if (_handlerRegistry && entry.Action != 0) {
    //       _handlerRegistry->runHandler(entry.Action, entry.op1, entry.op2, entry.op3);
    //   }
    // This caused handlers to execute TWICE (once here, once in executeHandlers)
    
    if (verbose || _debugModeVerbose) {
        LOG_INFO(LOG_CAT_STATE, "actionState: Stored action %d (op1=%d, op2=%d, op3=%d) for later execution",
                 entry.Action, entry.op1, entry.op2, entry.op3);
    }
}

// ============================================================================
// Scoreboard Methods
// ============================================================================

// Legacy scoreboard methods (backward compatible - use button 0)
void unifiedStateMachine::scoreboardStates(uint8_t shift) {
    // Legacy method - update button 0's scoreboard
    if (shift < SM_MAX_PAGES) {
        updateScoreboard(shift, 0);
    }
}

uint32_t unifiedStateMachine::getScoreboard(uint8_t index) const {
    // Legacy method - return button 0's scoreboard segment
    if (index < SM_SCOREBOARD_NUM_SEGMENTS) {
        return _stateScoreboard[0][index];
    }
    return 0;
}

void unifiedStateMachine::setScoreboard(uint32_t value, uint8_t index) {
    // Legacy method - set button 0's scoreboard segment
    if (index < SM_SCOREBOARD_NUM_SEGMENTS) {
        _stateScoreboard[0][index] = value;
    }
}

// Button-aware scoreboard methods (for coverage testing)
void unifiedStateMachine::updateScoreboard(uint8_t pageId, uint8_t buttonId) {
    // Validate button index
    if (buttonId >= SM_MAX_BUTTONS_PER_PAGE) {
        return;  // Invalid button ID
    }
    
    // Validate page ID
    if (pageId >= SM_MAX_PAGES) {
        return;  // Invalid page ID
    }
    
    // Determine which segment and bit position for this page
    uint8_t segmentIndex = pageId / SM_SCOREBOARD_SEGMENT_SIZE;
    uint8_t bitPosition = pageId % SM_SCOREBOARD_SEGMENT_SIZE;
    
    if (segmentIndex < SM_SCOREBOARD_NUM_SEGMENTS) {
        // Set the bit for this page in the button's scoreboard
        _stateScoreboard[buttonId][segmentIndex] |= (1UL << bitPosition);
        
        // For pages with fewer buttons, also set unused button slots when the highest valid button is pressed
        // This helps with coverage testing - if a page only has 2 buttons, pressing button 1 also marks
        // buttons 2-5 as "visited" for that page (since they don't exist)
        const menuDescription* menu = getMenuDescription(pageId);
        if (menu) {
            // Determine max buttons from menu type
            uint8_t maxButtons = 1;  // Default to 1 button
            switch (menu->menuType) {
                case 1: maxButtons = 1; break;  // ONExONE
                case 2: maxButtons = 2; break;  // ONExTWO
                case 3: maxButtons = 3; break;  // ONExTHREE
                case 4: maxButtons = 4; break;  // TWOxTWO
                case 6: maxButtons = 6; break;  // TWOxTHREE
                default: maxButtons = 1; break;
            }
            
            // If this is the highest valid button, also set all higher (unused) button slots
            if (buttonId == maxButtons - 1) {
                for (uint8_t btn = maxButtons; btn < SM_MAX_BUTTONS_PER_PAGE; btn++) {
                    _stateScoreboard[btn][segmentIndex] |= (1UL << bitPosition);
                }
            }
        }
    }
    
    if (_debugModeVerbose) {
        Serial.printf("Scoreboard[page=%d, btn=%d]: ", pageId, buttonId);
        for (int btn = 0; btn < SM_MAX_BUTTONS_PER_PAGE; btn++) {
            Serial.printf("btn%d[", btn);
            for (int seg = 0; seg < SM_SCOREBOARD_NUM_SEGMENTS; seg++) {
                Serial.printf("%08x", _stateScoreboard[btn][seg]);
                if (seg < SM_SCOREBOARD_NUM_SEGMENTS - 1) Serial.print("/");
            }
            Serial.print("] ");
        }
        Serial.println();
    }
}

void unifiedStateMachine::updateScoreboard(uint8_t pageId) {
    // Overload for button 0 (backward compatibility)
    updateScoreboard(pageId, 0);
}

void unifiedStateMachine::clearScoreboard() {
    // Clear all button scoreboards
    for (int btn = 0; btn < SM_MAX_BUTTONS_PER_PAGE; btn++) {
        for (int seg = 0; seg < SM_SCOREBOARD_NUM_SEGMENTS; seg++) {
            _stateScoreboard[btn][seg] = 0;
        }
    }
}

uint32_t unifiedStateMachine::getScoreboard(uint8_t buttonIndex, uint8_t segmentIndex) const {
    // Button-aware scoreboard access
    if (buttonIndex < SM_MAX_BUTTONS_PER_PAGE && segmentIndex < SM_SCOREBOARD_NUM_SEGMENTS) {
        return _stateScoreboard[buttonIndex][segmentIndex];
    }
    return 0;
}

void unifiedStateMachine::setScoreboard(uint32_t value, uint8_t buttonIndex, uint8_t segmentIndex) {
    // Button-aware scoreboard setter
    if (buttonIndex < SM_MAX_BUTTONS_PER_PAGE && segmentIndex < SM_SCOREBOARD_NUM_SEGMENTS) {
        _stateScoreboard[buttonIndex][segmentIndex] = value;
    }
}

// ============================================================================
// Validation Methods (from improved state machine)
// ============================================================================
validationResult unifiedStateMachine::validateTransition(const stateTableRuntime& trans) const {
    // Check page IDs
    if (trans.page > SM_MAX_PAGES && trans.page != DONT_CARE_PAGE) {
        return INVALID_PAGE_ID;
    }
    if (trans.nextPage > SM_MAX_PAGES && trans.nextPage != DONT_CARE_PAGE) {
        return INVALID_PAGE_ID;
    }
    
    // Check button IDs
    if (trans.button > SM_MAX_BUTTONS && trans.button != DONT_CARE_BUTTON) {
        return INVALID_BUTTON_ID;
    }
    if (trans.nextButton > SM_MAX_BUTTONS && trans.nextButton != DONT_CARE_BUTTON) {
        return INVALID_BUTTON_ID;
    }
    
    // Check event ID
    if (trans.event > eventMAX && trans.event != static_cast<EVENT_t>(DONT_CARE_EVENT)) {
        return INVALID_EVENT_ID;
    }
    
    // Check if destination page exists (if not DONTCARE)
    if (trans.nextPage != DONT_CARE_PAGE) {
        validationResult pageResult = validatePage(trans.nextPage);
        if (pageResult != VALID) {
            return UNDEFINED_STATE;
        }
    }
    
    // Check for wildcard overlap (if enabled)
    if (_wildcardDuplicateDetection && isWildcardOverlap(trans)) {
        return DUPLICATE_TRANSITION;
    }
    
    return VALID;
}

// Check if a transition overlaps with existing transitions considering wildcards
// A wildcard transition overlaps with a specific one if:
// - The wildcard would match the same (page, button, event) tuple
bool unifiedStateMachine::isWildcardOverlap(const stateTableRuntime& trans) const {
    // Check against PROGMEM table
    if (_progmemStateTable) {
        for (size_t i = 0; i < _progmemStateTableLen; i++) {
            stateTable entry;
            memcpy_P(&entry, &_progmemStateTable[i], sizeof(stateTable));
            
            // Check if trans would match the same inputs as entry
            bool pageOverlap = (trans.page == DONT_CARE_PAGE || entry.page == DONT_CARE_PAGE || trans.page == entry.page);
            bool buttonOverlap = (trans.button == DONT_CARE_BUTTON || entry.button == DONT_CARE_BUTTON || trans.button == entry.button);
            bool eventOverlap = (trans.event == DONT_CARE_EVENT || entry.event == DONT_CARE_EVENT || trans.event == entry.event);
            
            if (pageOverlap && buttonOverlap && eventOverlap) {
                // Found an overlap - but only report if one is more specific than the other
                // (exact duplicates are also overlaps)
                return true;
            }
        }
    }
    
    // Check against runtime table
    if (_runtimeStateTable) {
        for (size_t i = 0; i < _runtimeStateTableLen; i++) {
            const stateTableRuntime& entry = _runtimeStateTable[i];
            
            bool pageOverlap = (trans.page == DONT_CARE_PAGE || entry.page == DONT_CARE_PAGE || trans.page == entry.page);
            bool buttonOverlap = (trans.button == DONT_CARE_BUTTON || entry.button == DONT_CARE_BUTTON || trans.button == entry.button);
            bool eventOverlap = (trans.event == DONT_CARE_EVENT || entry.event == DONT_CARE_EVENT || trans.event == entry.event);
            
            if (pageOverlap && buttonOverlap && eventOverlap) {
                return true;
            }
        }
    }
    
    return false;
}

validationResult unifiedStateMachine::validatePage(uint8_t pageId) const {
    // Check PROGMEM menu table
    if (_progmemMenuTable) {
        for (size_t i = 0; i < _progmemMenuTableLen; i++) {
            menuDescription entry;
            memcpy_P(&entry, &_progmemMenuTable[i], sizeof(menuDescription));
            if (entry.menu == pageId) {
                return VALID;
            }
        }
    }
    
    // Check runtime menu table
    if (_runtimeMenuTable) {
        for (size_t i = 0; i < _runtimeMenuTableLen; i++) {
            if (_runtimeMenuTable[i].menu == pageId) {
                return VALID;
            }
        }
    }
    
    // Page not found - but allow it for backward compatibility
    // (legacy code may reference pages not in menu table)
    return VALID;  // Changed from UNDEFINED_STATE for compatibility
}

bool unifiedStateMachine::isPageReachable(uint8_t pageId) const {
    // Check if any transition leads to this page
    int16_t totalLen = _progmemStateTableLen + _runtimeStateTableLen;
    
    for (int16_t i = 0; i < totalLen; i++) {
        stateTable entry;
        if (i < _progmemStateTableLen) {
            memcpy_P(&entry, &_progmemStateTable[i], sizeof(stateTable));
        } else {
            int16_t runtimeIndex = i - _progmemStateTableLen;
            if (runtimeIndex < _runtimeStateTableLen) {
                entry.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            } else {
                continue;
            }
        }
        
        if (entry.nextPage == pageId) {
            return true;
        }
    }
    
    // Check if it's the initial state
    return (pageId == _state.page);
}

// ============================================================================
// Menu Description Access Methods
// ============================================================================
const menuDescription* unifiedStateMachine::getMenuDescription(uint8_t menuId) const {
    // V6.0: Check RUNTIME table FIRST - runtime entries override PROGMEM placeholders
    // This enables dynamic menu definitions to replace static placeholders
    if (_runtimeMenuTable) {
        for (size_t i = 0; i < _runtimeMenuTableLen; i++) {
            if (_runtimeMenuTable[i].menu == menuId) {
                // Return pointer to runtime entry (as menuDescription*)
                return reinterpret_cast<const menuDescription*>(&_runtimeMenuTable[i]);
            }
        }
    }
    
    // Fall back to PROGMEM table if not found in runtime
    if (_progmemMenuTable) {
        for (size_t i = 0; i < _progmemMenuTableLen; i++) {
            menuDescription entry;
            memcpy_P(&entry, &_progmemMenuTable[i], sizeof(menuDescription));
            if (entry.menu == menuId) {
                // Return pointer to PROGMEM entry (caller must use memcpy_P)
                return &_progmemMenuTable[i];
            }
        }
    }
    
    return nullptr;
}

const char* unifiedStateMachine::getMenuDescriptionString(uint8_t menuId) const {
    const menuDescription* menu = getMenuDescription(menuId);
    if (menu) {
        const char* result = nullptr;
        // Check if it's PROGMEM or runtime
        if (menu >= reinterpret_cast<const menuDescription*>(_progmemMenuTable) &&
            menu < reinterpret_cast<const menuDescription*>(_progmemMenuTable + _progmemMenuTableLen)) {
            menuDescription entry;
            memcpy_P(&entry, menu, sizeof(menuDescription));
            result = entry.desc;
        } else {
            // Runtime entry
            result = reinterpret_cast<const menuDescriptionRuntime*>(menu)->desc;
        }
        // V6.0: Guard against nullptr
        return result ? result : "";
    }
    return "";
}

uint8_t unifiedStateMachine::getMenuType(uint8_t menuId) const {
    const menuDescription* menu = getMenuDescription(menuId);
    if (menu) {
        if (menu >= reinterpret_cast<const menuDescription*>(_progmemMenuTable) &&
            menu < reinterpret_cast<const menuDescription*>(_progmemMenuTable + _progmemMenuTableLen)) {
            menuDescription entry;
            memcpy_P(&entry, menu, sizeof(menuDescription));
            return entry.menuType;
        } else {
            return reinterpret_cast<const menuDescriptionRuntime*>(menu)->menuType;
        }
    }
    return 0;
}

const char* unifiedStateMachine::getButtonDescription(uint8_t menuId, uint8_t button) const {
    if (button >= 6) return "";
    
    const menuDescription* menu = getMenuDescription(menuId);
    if (menu) {
        const char* result = nullptr;
        if (menu >= reinterpret_cast<const menuDescription*>(_progmemMenuTable) &&
            menu < reinterpret_cast<const menuDescription*>(_progmemMenuTable + _progmemMenuTableLen)) {
            menuDescription entry;
            memcpy_P(&entry, menu, sizeof(menuDescription));
            result = entry.buttonDesc[button].string;
        } else {
            result = reinterpret_cast<const menuDescriptionRuntime*>(menu)->buttonDesc[button].string;
        }
        // V6.0: Guard against nullptr from uninitialized button slots
        return result ? result : "";
    }
    return "";
}

const char* unifiedStateMachine::getButtonIcon(uint8_t menuId, uint8_t button) const {
    if (button >= 6) return "";
    
    const menuDescription* menu = getMenuDescription(menuId);
    if (menu) {
        const char* result = nullptr;
        if (menu >= reinterpret_cast<const menuDescription*>(_progmemMenuTable) &&
            menu < reinterpret_cast<const menuDescription*>(_progmemMenuTable + _progmemMenuTableLen)) {
            menuDescription entry;
            memcpy_P(&entry, menu, sizeof(menuDescription));
            result = entry.buttonDesc[button].icon;
        } else {
            result = reinterpret_cast<const menuDescriptionRuntime*>(menu)->buttonDesc[button].icon;
        }
        // V6.0: Guard against nullptr from uninitialized button slots
        return result ? result : "";
    }
    return "";
}

uint16_t unifiedStateMachine::getButtonEEAddress(uint8_t menuId, uint8_t button) const {
    if (button >= 6) return 0;
    
    const menuDescription* menu = getMenuDescription(menuId);
    if (menu) {
        if (menu >= reinterpret_cast<const menuDescription*>(_progmemMenuTable) &&
            menu < reinterpret_cast<const menuDescription*>(_progmemMenuTable + _progmemMenuTableLen)) {
            menuDescription entry;
            memcpy_P(&entry, menu, sizeof(menuDescription));
            return entry.buttonDesc[button].eeAddress;
        } else {
            return reinterpret_cast<const menuDescriptionRuntime*>(menu)->buttonDesc[button].eeAddress;
        }
    }
    return 0;
}

// ============================================================================
// Debug and Utility Methods
// ============================================================================
void unifiedStateMachine::printState(int16_t index, bool header) {
    stateTable entry;
    
    if (header) {
        Serial.printf("idx - \tpg,\tbt,\tev,\tnPg,\tnBt,\to1,\to2,\to3,\tAct \n");
    }
    
    // Get entry
    if (index < _progmemStateTableLen) {
        memcpy_P(&entry, &_progmemStateTable[index], sizeof(stateTable));
    } else {
        int16_t runtimeIndex = index - _progmemStateTableLen;
        if (runtimeIndex < _runtimeStateTableLen) {
            entry.page = _runtimeStateTable[runtimeIndex].page;
            entry.button = _runtimeStateTable[runtimeIndex].button;
            // substate bit set to 0 (reserved/unused)
            entry.event = _runtimeStateTable[runtimeIndex].event;
            entry.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            entry.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
            // nextSubstate bit set to 0 (reserved/unused)
            entry.op1 = _runtimeStateTable[runtimeIndex].op1;
            entry.op2 = _runtimeStateTable[runtimeIndex].op2;
            entry.op3 = _runtimeStateTable[runtimeIndex].op3;
            entry.Action = _runtimeStateTable[runtimeIndex].Action;
        } else {
            return;  // Invalid index
        }
    }
    
    Serial.printf("%3d - \t%d,\t%d,\t%d,\t%d,\t%d,\t%d,\t%d,\t%d,\t%d - \t%08x\n",
                 index,
                 (uint8_t)entry.page,
                 (uint8_t)entry.button,
                 (uint8_t)entry.event,
                 (uint8_t)entry.nextPage,
                 (uint8_t)entry.nextButton,
                 (uint8_t)entry.op1,
                 (uint8_t)entry.op2,
                 (uint8_t)entry.op3,
                 (uint8_t)entry.Action,
                 entry.longValue);
}

void unifiedStateMachine::printState(struct state state, bool header) {
    if (header) {
        Serial.printf("idx - \tpg,\tbt,\tev,\tnPg,\tnBt,\to1,\to2,\to3,\tAct \n");
    }
    Serial.printf("   - \t%d,\t%d,\t%d,\t%d,\t%d,\t%d,\t%d,\t%d,\t%d\n",
                 state.page, state.button, state.event,
                 state.nextPage, state.nextButton,
                 state.op1, state.op2, state.op3, state.Action);
}

void unifiedStateMachine::messageState(int16_t index) {
    printState(index, false);
}

void unifiedStateMachine::dumpTable(uint8_t type) {
    int16_t totalLen = _progmemStateTableLen + _runtimeStateTableLen;
    for (int16_t x = 0; x < totalLen; x++) {
        printState(x, x == 0);
    }
}

void unifiedStateMachine::scanForDuplicateTransitions(bool verbose) {
    if (verbose || _debugModeVerbose) {
        Serial.println("\n=== SCANNING FOR DUPLICATE TRANSITIONS ===");
    }
    
    int duplicateCount = 0;
    int16_t totalLen = _progmemStateTableLen + _runtimeStateTableLen;
    
    // Compare every entry with every other entry
    for (int i = 0; i < totalLen; i++) {
        stateTable entry1;
        if (i < _progmemStateTableLen) {
            memcpy_P(&entry1, &_progmemStateTable[i], sizeof(stateTable));
        } else {
            int16_t runtimeIndex = i - _progmemStateTableLen;
            if (runtimeIndex < _runtimeStateTableLen) {
                entry1.page = _runtimeStateTable[runtimeIndex].page;
                entry1.button = _runtimeStateTable[runtimeIndex].button;
                // substate bit set to 0 (reserved/unused)
                entry1.event = _runtimeStateTable[runtimeIndex].event;
                entry1.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
                entry1.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
                // nextSubstate bit set to 0 (reserved/unused)
                entry1.op1 = _runtimeStateTable[runtimeIndex].op1;
                entry1.op2 = _runtimeStateTable[runtimeIndex].op2;
                entry1.op3 = _runtimeStateTable[runtimeIndex].op3;
                entry1.Action = _runtimeStateTable[runtimeIndex].Action;
            } else {
                continue;
            }
        }
        
        for (int j = i + 1; j < totalLen; j++) {
            stateTable entry2;
            if (j < _progmemStateTableLen) {
                memcpy_P(&entry2, &_progmemStateTable[j], sizeof(stateTable));
            } else {
                int16_t runtimeIndex = j - _progmemStateTableLen;
                if (runtimeIndex < _runtimeStateTableLen) {
                    entry2.page = _runtimeStateTable[runtimeIndex].page;
                    entry2.button = _runtimeStateTable[runtimeIndex].button;
                    // substate bit set to 0 (reserved/unused)
                    entry2.event = _runtimeStateTable[runtimeIndex].event;
                    entry2.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
                    entry2.nextButton = _runtimeStateTable[runtimeIndex].nextButton;
                    // nextSubstate bit set to 0 (reserved/unused)
                    entry2.op1 = _runtimeStateTable[runtimeIndex].op1;
                    entry2.op2 = _runtimeStateTable[runtimeIndex].op2;
                    entry2.op3 = _runtimeStateTable[runtimeIndex].op3;
                    entry2.Action = _runtimeStateTable[runtimeIndex].Action;
                } else {
                    continue;
                }
            }
            
            // Check for duplicate transitions
            // Note: substate check removed - was never used
            bool sameFromState = (entry1.page == entry2.page) &&
                                (entry1.button == entry2.button) &&
                                (entry1.event == entry2.event);
            
            if (sameFromState) {
                duplicateCount++;
                if (verbose || _debugModeVerbose) {
                    Serial.printf("DUPLICATE #%d: Entries %d and %d\n", duplicateCount, i, j);
                    Serial.printf("  From State: page=%d, button=%d, event=%d\n",
                                 entry1.page, entry1.button, entry1.event);
                }
            }
        }
    }
    
    if (verbose || _debugModeVerbose) {
        Serial.printf("=== SCAN COMPLETE: Found %d duplicate transitions ===\n\n", duplicateCount);
    }
}

// Note: logState() is implemented in iUnifiedStateMachine.cpp

void unifiedStateMachine::resetStatistics() {
    _stats = stateMachineStats();
}

void unifiedStateMachine::unpackTableEntry(const stateTable* ptr, stateTable& ptrb) {
    ptrb = *ptr;
}

// Placeholder methods (from legacy, if needed)
int16_t unifiedStateMachine::stressState(int16_t count, int16_t sdel, int16_t ldel, bool easy) {
    // TODO: Implement stress testing
    return 0;
}

void unifiedStateMachine::setEncoderMode() {
    // TODO: Implement encoder mode
}

void unifiedStateMachine::resetEncoderMode() {
    // TODO: Implement encoder mode reset
}

int16_t unifiedStateMachine::getEncoderMode() {
    // TODO: Implement encoder mode query
    return 0;
}

// ============================================================================
// Comprehensive Validation Methods (Priority 1)
// ============================================================================
validationResult unifiedStateMachine::validateStateMachine() const {
    // Check for unreachable states
    if (!isPageReachable(_state.page)) {
        return UNREACHABLE_PAGE;
    }
    
    // Check for dangling states
    if (hasDanglingStates()) {
        return DANGLING_PAGE;
    }
    
    // Check for circular dependencies
    if (hasCircularDependencies()) {
        return CIRCULAR_DEPENDENCY;
    }
    
    return VALID;
}

validationResult unifiedStateMachine::validateConfiguration() const {
    return validateStateMachine();
}

bool unifiedStateMachine::hasDanglingStates() const {
    // Check if any states have no outgoing transitions
    // Get all unique page IDs from menu tables
    bool pageHasTransition[SM_MAX_PAGES + 1] = {false};
    
    // Mark pages that have outgoing transitions
    int16_t totalLen = _progmemStateTableLen + _runtimeStateTableLen;
    for (int16_t i = 0; i < totalLen; i++) {
        stateTable entry;
        if (i < _progmemStateTableLen) {
            memcpy_P(&entry, &_progmemStateTable[i], sizeof(stateTable));
        } else {
            int16_t runtimeIndex = i - _progmemStateTableLen;
            if (runtimeIndex < _runtimeStateTableLen) {
                entry.page = _runtimeStateTable[runtimeIndex].page;
                entry.button = _runtimeStateTable[runtimeIndex].button;
            } else {
                continue;
            }
        }
        
        if (entry.page != DONT_CARE_PAGE && entry.page < SM_MAX_PAGES) {
            pageHasTransition[entry.page] = true;
        }
    }
    
    // Check all pages in menu tables
    if (_progmemMenuTable) {
        for (size_t i = 0; i < _progmemMenuTableLen; i++) {
            menuDescription entry;
            memcpy_P(&entry, &_progmemMenuTable[i], sizeof(menuDescription));
            if (entry.menu < SM_MAX_PAGES && !pageHasTransition[entry.menu]) {
                return true;  // Found dangling state
            }
        }
    }
    
    if (_runtimeMenuTable) {
        for (size_t i = 0; i < _runtimeMenuTableLen; i++) {
            if (_runtimeMenuTable[i].menu < SM_MAX_PAGES && 
                !pageHasTransition[_runtimeMenuTable[i].menu]) {
                return true;  // Found dangling state
            }
        }
    }
    
    return false;
}

bool unifiedStateMachine::hasCircularDependencies() const {
    // Simple cycle detection - check for transitions that form cycles
    // Note: Self-loops are allowed, so we skip those
    int16_t totalLen = _progmemStateTableLen + _runtimeStateTableLen;
    
    for (int16_t i = 0; i < totalLen; i++) {
        stateTable entry1;
        if (i < _progmemStateTableLen) {
            memcpy_P(&entry1, &_progmemStateTable[i], sizeof(stateTable));
        } else {
            int16_t runtimeIndex = i - _progmemStateTableLen;
            if (runtimeIndex < _runtimeStateTableLen) {
                entry1.page = _runtimeStateTable[runtimeIndex].page;
                entry1.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
            } else {
                continue;
            }
        }
        
        // Skip self-loops and DONT_CARE pages
        if (entry1.page == entry1.nextPage || 
            entry1.page == DONT_CARE_PAGE || 
            entry1.nextPage == DONT_CARE_PAGE) {
            continue;
        }
        
        // Check if nextPage has a transition back to page (simple cycle)
        for (int16_t j = 0; j < totalLen; j++) {
            stateTable entry2;
            if (j < _progmemStateTableLen) {
                memcpy_P(&entry2, &_progmemStateTable[j], sizeof(stateTable));
            } else {
                int16_t runtimeIndex = j - _progmemStateTableLen;
                if (runtimeIndex < _runtimeStateTableLen) {
                    entry2.page = _runtimeStateTable[runtimeIndex].page;
                    entry2.nextPage = _runtimeStateTable[runtimeIndex].nextPage;
                } else {
                    continue;
                }
            }
            
            // Found a cycle: page -> nextPage -> back to page
            if (entry2.page == entry1.nextPage && 
                entry2.nextPage == entry1.page &&
                entry2.page != DONT_CARE_PAGE &&
                entry2.nextPage != DONT_CARE_PAGE) {
                return true;
            }
        }
    }
    
    return false;
}

// ============================================================================
// Table Capacity Queries (Priority 1)
// ============================================================================
size_t unifiedStateMachine::getStateCount() const {
    size_t count = 0;
    
    // Count PROGMEM menu entries
    if (_progmemMenuTable) {
        count += _progmemMenuTableLen;
    }
    
    // Count runtime menu entries
    if (_runtimeMenuTable) {
        count += _runtimeMenuTableLen;
    }
    
    return count;
}

size_t unifiedStateMachine::getTransitionCount() const {
    return _progmemStateTableLen + _runtimeStateTableLen;
}

size_t unifiedStateMachine::getAvailableTransitions() const {
    if (_runtimeStateTableCapacity == 0) {
        // PROGMEM-only mode - no runtime capacity
        return 0;
    }
    return _runtimeStateTableCapacity - _runtimeStateTableLen;
}

size_t unifiedStateMachine::getAvailableStates() const {
    if (_runtimeMenuTableCapacity == 0) {
        // PROGMEM-only mode - no runtime capacity
        return 0;
    }
    return _runtimeMenuTableCapacity - _runtimeMenuTableLen;
}

size_t unifiedStateMachine::getMaxTransitions() const {
    // Return the maximum capacity (PROGMEM + runtime)
    return _progmemStateTableLen + _runtimeStateTableCapacity;
}

size_t unifiedStateMachine::getMaxStates() const {
    // Return the maximum capacity (PROGMEM + runtime)
    return _progmemMenuTableLen + _runtimeMenuTableCapacity;
}

// ============================================================================
// Error Description (Priority 1)
// ============================================================================
const char* unifiedStateMachine::getErrorDescription(validationResult errorCode) const {
    switch (errorCode) {
        case VALID: return "Valid";
        case INVALID_PAGE_ID: return "Invalid page ID";
        case INVALID_BUTTON_ID: return "Invalid button ID";
        case INVALID_EVENT_ID: return "Invalid event ID";
        case INVALID_TRANSITION: return "Invalid transition";
        case DUPLICATE_TRANSITION: return "Duplicate transition";
        case DUPLICATE_PAGE: return "Duplicate page";
        case UNREACHABLE_PAGE: return "Unreachable page";
        case DANGLING_PAGE: return "Dangling page";
        case UNDEFINED_STATE: return "Undefined state";
        case CIRCULAR_DEPENDENCY: return "Circular dependency";
        case MAX_TRANSITIONS_EXCEEDED: return "Maximum transitions exceeded";
        case MAX_PAGES_EXCEEDED: return "Maximum pages exceeded";
        default: return "Unknown error";
    }
}

// ============================================================================
// Clear/Reset Methods (Priority 1)
// ============================================================================
void unifiedStateMachine::clearConfiguration() {
    // Clear all runtime tables
    clearRuntimeTables();
    
    // Reset state to initial
    _state = {0};
    _lastState = {0};
    
    // Reset statistics
    resetStatistics();
}

void unifiedStateMachine::resetAllRuntime() {
    // Alias for clearRuntimeTables
    clearRuntimeTables();
}

void unifiedStateMachine::clearTransitions() {
    // Clear only runtime transitions (PROGMEM transitions remain)
    if (_runtimeStateTable) {
        _runtimeStateTableLen = 0;
    }
}

// ============================================================================
// Table Persistence Implementation (V6.0)
// Using iConfigProvider native section/key-value storage
// ============================================================================

// Helper: Save a single menu to config using section "menu_N"
void unifiedStateMachine::saveMenuToConfig(iConfigProvider* config, const menuDescriptionRuntime& menu) const {
    String section = "menu_" + String(menu.menu);
    
    config->setValue(section, "type", String(menu.menuType));
    config->setValue(section, "desc", menu.desc ? menu.desc : "");
    
    // Store each button's properties
    for (int i = 0; i < 6; i++) {
        String prefix = "btn" + String(i) + "_";
        config->setValue(section, prefix + "icon", menu.buttonDesc[i].icon ? menu.buttonDesc[i].icon : "");
        config->setValue(section, prefix + "str", menu.buttonDesc[i].string ? menu.buttonDesc[i].string : "");
        config->setValue(section, prefix + "ee", String(menu.buttonDesc[i].eeAddress));
    }
}

// Helper: Save a single transition to config using section "trans_N"  
void unifiedStateMachine::saveTransitionToConfig(iConfigProvider* config, const stateTableRuntime& trans, int index) const {
    String section = "trans_" + String(index);
    
    config->setValue(section, "p", String(trans.page));
    config->setValue(section, "b", String(trans.button));
    config->setValue(section, "e", String(trans.event));
    config->setValue(section, "np", String(trans.nextPage));
    config->setValue(section, "nb", String(trans.nextButton));
    config->setValue(section, "o1", String(trans.op1));
    config->setValue(section, "o2", String(trans.op2));
    config->setValue(section, "o3", String(trans.op3));
    config->setValue(section, "a", String(trans.Action));
}

// Helper: Load a menu from config section "menu_N"
bool unifiedStateMachine::loadMenuFromConfig(iConfigProvider* config, uint8_t menuId, menuDescriptionRuntime& menu) const {
    String section = "menu_" + String(menuId);
    
    // Check if section exists by looking for required field
    String typeStr = config->getValue(section, "type");
    if (typeStr.length() == 0) return false;
    
    menu.menu = menuId;
    menu.menuType = typeStr.toInt();
    
    // Note: desc string - we need to store it persistently
    // The configManager returns String, but we need const char*
    // This is handled by storing in a string pool (see loadTables)
    
    // Load button properties
    for (int i = 0; i < 6; i++) {
        String prefix = "btn" + String(i) + "_";
        // Note: icon and str strings need persistent storage (handled by caller)
        menu.buttonDesc[i].eeAddress = config->getValue(section, prefix + "ee").toInt();
    }
    
    return true;
}

// Helper: Load a transition from config section "trans_N"
bool unifiedStateMachine::loadTransitionFromConfig(iConfigProvider* config, int index, stateTableRuntime& trans) const {
    String section = "trans_" + String(index);
    
    // Check if section exists
    String pStr = config->getValue(section, "p");
    if (pStr.length() == 0) return false;
    
    trans.page = pStr.toInt();
    trans.button = config->getValue(section, "b").toInt();
    trans.event = static_cast<EVENT_t>(config->getValue(section, "e").toInt());
    trans.nextPage = config->getValue(section, "np").toInt();
    trans.nextButton = config->getValue(section, "nb").toInt();
    trans.op1 = config->getValue(section, "o1").toInt();
    trans.op2 = config->getValue(section, "o2").toInt();
    trans.op3 = config->getValue(section, "o3").toInt();
    trans.Action = config->getValue(section, "a").toInt();
    
    return true;
}

bool unifiedStateMachine::saveTables(iConfigProvider* config, const char* section, TableSource source) {
    if (!config) return false;
    
    int menuCount = 0;
    int transCount = 0;
    
    // Save menus based on source
    if (source == TableSource::PROGMEM_ONLY || source == TableSource::MERGED) {
        if (_progmemMenuTable) {
            for (size_t i = 0; i < _progmemMenuTableLen; i++) {
                menuDescription entry;
                memcpy_P(&entry, &_progmemMenuTable[i], sizeof(menuDescription));
                
                // For MERGED, skip if overridden by runtime
                if (source == TableSource::MERGED && _runtimeMenuTable) {
                    bool overridden = false;
                    for (size_t j = 0; j < _runtimeMenuTableLen; j++) {
                        if (_runtimeMenuTable[j].menu == entry.menu) {
                            overridden = true;
                            break;
                        }
                    }
                    if (overridden) continue;
                }
                
                menuDescriptionRuntime rtEntry(entry);
                saveMenuToConfig(config, rtEntry);
                menuCount++;
            }
        }
    }
    
    if (source == TableSource::RUNTIME_ONLY || source == TableSource::MERGED) {
        if (_runtimeMenuTable) {
            for (size_t i = 0; i < _runtimeMenuTableLen; i++) {
                saveMenuToConfig(config, _runtimeMenuTable[i]);
                menuCount++;
            }
        }
    }
    
    // Save transitions based on source
    if (source == TableSource::PROGMEM_ONLY || source == TableSource::MERGED) {
        if (_progmemStateTable) {
            for (size_t i = 0; i < _progmemStateTableLen; i++) {
                stateTable entry;
                memcpy_P(&entry, &_progmemStateTable[i], sizeof(stateTable));
                stateTableRuntime rtEntry(entry);
                saveTransitionToConfig(config, rtEntry, transCount++);
            }
        }
    }
    
    if (source == TableSource::RUNTIME_ONLY || source == TableSource::MERGED) {
        if (_runtimeStateTable) {
            for (size_t i = 0; i < _runtimeStateTableLen; i++) {
                saveTransitionToConfig(config, _runtimeStateTable[i], transCount++);
            }
        }
    }
    
    // Store metadata in the specified section
    if (section) {
        config->setValue(section, "menuCount", String(menuCount));
        config->setValue(section, "transCount", String(transCount));
        config->setValue(section, "version", "6.0");
    }
    
    return true;
}

int unifiedStateMachine::loadTables(iConfigProvider* config, const char* section) {
    if (!config) return -1;
    
    int loadedCount = 0;
    
    // Load transitions - iterate until section not found
    int transIndex = 0;
    while (true) {
        stateTableRuntime trans;
        if (!loadTransitionFromConfig(config, transIndex, trans)) {
            break;  // No more transitions
        }
        
        if (addTransition(trans) == VALID) {
            loadedCount++;
        }
        transIndex++;
    }
    
    // Note: Menu loading requires string storage management
    // The menu description strings (icon, string, desc) need to persist
    // For now, we focus on transitions which are fully numeric
    // Menu loading can be enhanced with a string pool mechanism
    
    return loadedCount;
}

// JSON export/import for debugging and external interchange
String unifiedStateMachine::menuToJson(const menuDescriptionRuntime& menu) const {
    String json = "{";
    json += "\"id\":" + String(menu.menu) + ",";
    json += "\"type\":" + String(menu.menuType) + ",";
    json += "\"desc\":\"" + String(menu.desc ? menu.desc : "") + "\",";
    json += "\"btn\":[";
    for (int i = 0; i < 6; i++) {
        if (i > 0) json += ",";
        json += "{\"i\":\"" + String(menu.buttonDesc[i].icon ? menu.buttonDesc[i].icon : "") + "\",";
        json += "\"s\":\"" + String(menu.buttonDesc[i].string ? menu.buttonDesc[i].string : "") + "\",";
        json += "\"e\":" + String(menu.buttonDesc[i].eeAddress) + "}";
    }
    json += "]}";
    return json;
}

String unifiedStateMachine::transitionToJson(const stateTableRuntime& trans) const {
    String json = "{";
    json += "\"p\":" + String(trans.page) + ",";
    json += "\"b\":" + String(trans.button) + ",";
    json += "\"e\":" + String(trans.event) + ",";
    json += "\"np\":" + String(trans.nextPage) + ",";
    json += "\"nb\":" + String(trans.nextButton) + ",";
    json += "\"o1\":" + String(trans.op1) + ",";
    json += "\"o2\":" + String(trans.op2) + ",";
    json += "\"o3\":" + String(trans.op3) + ",";
    json += "\"a\":" + String(trans.Action) + "}";
    return json;
}

String unifiedStateMachine::tablesToJson(TableSource source) const {
    String json = "{\"version\":\"6.0\",\"menus\":[";
    bool first = true;
    
    // Menus
    if (source == TableSource::PROGMEM_ONLY || source == TableSource::MERGED) {
        if (_progmemMenuTable) {
            for (size_t i = 0; i < _progmemMenuTableLen; i++) {
                menuDescription entry;
                memcpy_P(&entry, &_progmemMenuTable[i], sizeof(menuDescription));
                
                if (source == TableSource::MERGED && _runtimeMenuTable) {
                    bool overridden = false;
                    for (size_t j = 0; j < _runtimeMenuTableLen; j++) {
                        if (_runtimeMenuTable[j].menu == entry.menu) { overridden = true; break; }
                    }
                    if (overridden) continue;
                }
                
                if (!first) json += ",";
                json += menuToJson(menuDescriptionRuntime(entry));
                first = false;
            }
        }
    }
    
    if (source == TableSource::RUNTIME_ONLY || source == TableSource::MERGED) {
        if (_runtimeMenuTable) {
            for (size_t i = 0; i < _runtimeMenuTableLen; i++) {
                if (!first) json += ",";
                json += menuToJson(_runtimeMenuTable[i]);
                first = false;
            }
        }
    }
    
    json += "],\"transitions\":[";
    first = true;
    
    // Transitions
    if (source == TableSource::PROGMEM_ONLY || source == TableSource::MERGED) {
        if (_progmemStateTable) {
            for (size_t i = 0; i < _progmemStateTableLen; i++) {
                stateTable entry;
                memcpy_P(&entry, &_progmemStateTable[i], sizeof(stateTable));
                if (!first) json += ",";
                json += transitionToJson(stateTableRuntime(entry));
                first = false;
            }
        }
    }
    
    if (source == TableSource::RUNTIME_ONLY || source == TableSource::MERGED) {
        if (_runtimeStateTable) {
            for (size_t i = 0; i < _runtimeStateTableLen; i++) {
                if (!first) json += ",";
                json += transitionToJson(_runtimeStateTable[i]);
                first = false;
            }
        }
    }
    
    json += "]}";
    return json;
}

bool unifiedStateMachine::menuFromJson(const String& json, menuDescriptionRuntime& menu) const {
    // Simplified - for full implementation use ArduinoJson
    int idStart = json.indexOf("\"id\":") + 5;
    if (idStart < 5) return false;
    menu.menu = json.substring(idStart, json.indexOf(",", idStart)).toInt();
    menu.menuType = json.substring(json.indexOf("\"type\":") + 7, json.indexOf(",", json.indexOf("\"type\":"))).toInt();
    return true;
}

bool unifiedStateMachine::transitionFromJson(const String& json, stateTableRuntime& trans) const {
    int pStart = json.indexOf("\"p\":") + 4;
    if (pStart < 4) return false;
    
    trans.page = json.substring(pStart, json.indexOf(",", pStart)).toInt();
    trans.button = json.substring(json.indexOf("\"b\":") + 4, json.indexOf(",", json.indexOf("\"b\":"))).toInt();
    trans.event = static_cast<EVENT_t>(json.substring(json.indexOf("\"e\":") + 4, json.indexOf(",", json.indexOf("\"e\":"))).toInt());
    trans.nextPage = json.substring(json.indexOf("\"np\":") + 5, json.indexOf(",", json.indexOf("\"np\":"))).toInt();
    trans.nextButton = json.substring(json.indexOf("\"nb\":") + 5, json.indexOf(",", json.indexOf("\"nb\":"))).toInt();
    trans.op1 = json.substring(json.indexOf("\"o1\":") + 5, json.indexOf(",", json.indexOf("\"o1\":"))).toInt();
    trans.op2 = json.substring(json.indexOf("\"o2\":") + 5, json.indexOf(",", json.indexOf("\"o2\":"))).toInt();
    trans.op3 = json.substring(json.indexOf("\"o3\":") + 5, json.indexOf(",", json.indexOf("\"o3\":"))).toInt();
    trans.Action = json.substring(json.indexOf("\"a\":") + 4, json.indexOf("}", json.indexOf("\"a\":"))).toInt();
    return true;
}

int unifiedStateMachine::tablesFromJson(const String& json) {
    int loadedCount = 0;
    
    // Parse transitions from JSON array
    int transStart = json.indexOf("\"transitions\":[") + 15;
    int transEnd = json.indexOf("]", transStart);
    
    if (transStart > 15 && transEnd > transStart) {
        int pos = transStart;
        while (pos < transEnd) {
            int objStart = json.indexOf("{", pos);
            int objEnd = json.indexOf("}", objStart);
            if (objStart < 0 || objEnd < 0 || objStart >= transEnd) break;
            
            stateTableRuntime trans;
            if (transitionFromJson(json.substring(objStart, objEnd + 1), trans)) {
                if (addTransition(trans) == VALID) loadedCount++;
            }
            pos = objEnd + 1;
        }
    }
    
    return loadedCount;
}

