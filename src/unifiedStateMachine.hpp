/* ************************************************************************************
 * unifiedStateMachine.hpp
 ************************************************************************************
 * Unified State Machine Implementation - Default Implementation
 * 
 * Merges legacy stateMachine and improved staticImprovedStateMachine capabilities
 * into a single, flexible state machine supporting both compile-time and runtime
 * state table management.
 ************************************************************************************
 * Copyright (c)       2016-2025 Peter K Green            - pkg40@yahoo.com
 ************************************************************************************
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the
 * Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
 * PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF
 * CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE
 * OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 ************************************************************************************
 *
 * ============================================================================
 * OVERVIEW
 * ============================================================================
 *
 * This unified state machine provides a complete menu/navigation system with:
 *
 *   - PROGMEM tables: Compile-time state tables stored in flash (memory efficient)
 *   - Runtime tables: Dynamic state modification at runtime
 *   - Hybrid mode: Both PROGMEM and runtime tables active simultaneously
 *   - Validation: Comprehensive state table validation and error reporting
 *   - Scoreboard: Test coverage tracking for state transitions
 *   - Persistence: Save/load state tables to/from JSON configuration
 *
 * State Machine Concepts:
 *
 *     +-----------+       EVENT      +-----------+
 *     |  Page 1   | =================>  Page 2   |
 *     |  Button 0 |  (state table    |  Button 0 |
 *     +-----------+   transition)    +-----------+
 *           |                              |
 *           | BUTTON_PRESS                 | BUTTON_PRESS
 *           v                              v
 *     +-----------+                  +-----------+
 *     |  Page 1   |                  |  Page 2   |
 *     |  Button 1 |                  |  Button 1 |
 *     +-----------+                  +-----------+
 *
 * Each state is defined by (page, button) pair. State transitions are triggered
 * by events and defined in the state table. Menu descriptions provide UI text.
 *
 * ============================================================================
 * INITIALIZATION MODES
 * ============================================================================
 *
 * 1. PROGMEM Only (smallest RAM footprint):
 *    ```cpp
 *    unifiedStateMachine sm;
 *    sm.Init(initialState, stateTable, tableLen, menuTable, menuLen);
 *    ```
 *
 * 2. Runtime Only (fully dynamic):
 *    ```cpp
 *    sm.InitRuntime(initialState, 64, 32);  // capacity for states/menus
 *    sm.addTransition({page, btn, event, targetPage, targetBtn, handler});
 *    sm.addPage({pageId, "Menu Title", buttons[], ...});
 *    ```
 *
 * 3. Hybrid (PROGMEM base + runtime additions):
 *    ```cpp
 *    sm.InitHybrid(initialState,
 *                  progmemStateTable, stateLen,
 *                  progmemMenuTable, menuLen,
 *                  runtimeCapacity, menuCapacity);
 *    // Runtime additions overlay PROGMEM
 *    sm.addTransition({...});
 *    ```
 *
 * ============================================================================
 * EVENT PROCESSING
 * ============================================================================
 *
 * The event processing flow:
 *
 *   1. Event received (button press, encoder turn, etc.)
 *   2. Search state table for matching (page, button, event)
 *   3. If found: execute handler, transition to new state
 *   4. If not found: check for wildcard (ANY_PAGE, ANY_BUTTON) matches
 *   5. Update scoreboard for test coverage
 *
 * Search order: Runtime tables first, then PROGMEM (runtime can override)
 *
 * ============================================================================
 * HANDLER EXECUTION
 * ============================================================================
 *
 * State transitions can trigger handler execution:
 *
 *   - handler_ID in state table row triggers baseHandler::runHandler()
 *   - Handler receives op1, op2, op3 parameters from state table
 *   - Handlers registered via setHandlerRegistry()
 *
 * ============================================================================
 * VALIDATION FEATURES
 * ============================================================================
 *
 * When validation is enabled:
 *
 *   - validateTransition(): Check for duplicate/conflicting transitions
 *   - validatePage(): Ensure all referenced pages exist
 *   - isPageReachable(): Verify pages are navigable
 *   - hasDanglingStates(): Find unreachable states
 *   - scanForDuplicateTransitions(): Identify redundant entries
 *
 * @see iUnifiedStateMachine.hpp for interface definition
 * @see unifiedStateMachineTypes.h for data structures
 ************************************************************************************/
#pragma once

#include "iUnifiedStateMachine.hpp"
#include "unifiedStateMachineTypes.h"
#include <logger.hpp>
#include <cstddef>
#include <cstdint>

// Forward declaration for handler registry
// baseHandler must be defined by the application (typically in baseHandler.hpp)
class baseHandler;

// ============================================================================
// Unified State Machine Implementation (Default)
// ============================================================================
class unifiedStateMachine : public iUnifiedStateMachine {
protected:
    // PROGMEM tables (compile-time, optional)
    const stateTable* _progmemStateTable;
    size_t _progmemStateTableLen;
    const menuDescription* _progmemMenuTable;
    size_t _progmemMenuTableLen;
    
    // Runtime tables (dynamic, optional)
    stateTableRuntime* _runtimeStateTable;
    size_t _runtimeStateTableLen;
    size_t _runtimeStateTableCapacity;
    menuDescriptionRuntime* _runtimeMenuTable;
    size_t _runtimeMenuTableLen;
    size_t _runtimeMenuTableCapacity;
    
    // Current state
    struct state _state;
    struct state _lastState;
    
    // Handler registry (simple ID-based approach)
    baseHandler* _handlerRegistry;
    
    // Scoreboard (button-aware for coverage testing)
    // Format: [buttonIndex][segmentIndex] - tracks page visits per button
    uint32_t _stateScoreboard[SM_MAX_BUTTONS_PER_PAGE][SM_SCOREBOARD_NUM_SEGMENTS];
    
    // Legacy scoreboard (backward compatibility - maps to button 0)
    // Kept for compatibility, but now uses _stateScoreboard[0]
    
    // Safety and validation (from improved)
    bool _validationEnabled;
    bool _wildcardDuplicateDetection;  // Detect wildcards that overlap with specific transitions
    bool _debugModeVerbose;
    stateMachineStats _stats;
    
    // Index tracking (for searchState)
    int16_t _index;
    
    // Helper methods
    int16_t searchState(int16_t startIndex, int16_t lastIndex, EVENT_t event, bool verbose = false);
    void unpackTableEntry(const stateTable* ptr, stateTable& ptrb);
    void actionState(int16_t index, bool verbose = false);
    uint16_t updateState(int16_t index);
    
    // Validation methods (from improved) - private helpers
    validationResult validateTransition(const stateTableRuntime& trans) const;
    validationResult validatePage(uint8_t pageId) const;
    bool isWildcardOverlap(const stateTableRuntime& trans) const;
    
public:
    // Constructor
    unifiedStateMachine();
    
    /**
     * @brief Destructor - frees runtime-allocated state and menu tables
     * 
     * MEMORY SAFETY: Required because InitRuntime() and InitHybrid() 
     * allocate arrays with new[]. Without this, those allocations leak.
     */
    virtual ~unifiedStateMachine();
    
    // ========================================================================
    // Interface Implementation - Initialization Methods
    // ========================================================================
    
    virtual void Init(state initialState, 
                      const stateTable* stateTable, uint16_t stateTableLen,
                      const menuDescription* menuTable = nullptr, size_t menuTableLen = 0) override;
    
    virtual void InitRuntime(state initialState, 
                             size_t stateTableCapacity = 64,
                             size_t menuTableCapacity = 32) override;
    
    virtual void InitHybrid(state initialState,
                            const stateTable* progmemStateTable, uint16_t progmemStateTableLen,
                            const menuDescription* progmemMenuTable = nullptr, size_t progmemMenuTableLen = 0,
                            size_t runtimeStateTableCapacity = 64,
                            size_t runtimeMenuTableCapacity = 32) override;
    
    virtual void setHandlerRegistry(baseHandler* registry) override { _handlerRegistry = registry; }
    
    // ========================================================================
    // Interface Implementation - Runtime Table Management
    // ========================================================================
    
    // Convenience methods (matching improved state machine API)
    virtual validationResult addTransition(const stateTableRuntime& trans) override;
    virtual validationResult addPage(const menuDescriptionRuntime& menu) override;
    // Bring in the simplified addTransition overload from base class
    using iUnifiedStateMachine::addTransition;
    // addState() is inherited from interface as alias for addPage()
    
    // Explicit runtime methods (for clarity when needed)
    virtual validationResult addRuntimeTransition(const stateTableRuntime& trans) override;
    virtual validationResult addRuntimeMenu(const menuDescriptionRuntime& menu) override;
    virtual void clearRuntimeTables() override;
    
    // ========================================================================
    // Interface Implementation - State Management
    // ========================================================================
    
    virtual void Reset() override;
    virtual void putState(state newState, bool verbose = false) override;
    virtual void putPage(uint8_t page, bool verbose = false) override;
    virtual void putButton(uint8_t button, bool verbose = false) override;
    virtual void putLastPage() override;
    virtual void putLastButton() override;
    virtual uint16_t forceState(uint8_t page, uint8_t button) override;
    
    // ========================================================================
    // Interface Implementation - State Queries
    // ========================================================================
    
    virtual struct state getState() const override { return _state; }
    virtual struct state getLastState() const override { return _lastState; }
    virtual uint8_t getStatePage() const override { return _state.page; }
    virtual uint8_t getStateButton() const override { return _state.button; }
    virtual uint8_t getLastStatePage() const override { return _lastState.page; }
    virtual uint8_t getLastStateButton() const override { return _lastState.button; }
    
    // ========================================================================
    // Interface Implementation - Event Processing
    // ========================================================================
    
    virtual uint16_t eventState(EVENT_t event, int16_t index, uint8_t page, uint8_t button, bool verbose = false) override;
    
    // ========================================================================
    // Interface Implementation - Scoreboard Methods
    // ========================================================================
    
    // Legacy scoreboard methods (segment-only, backward compatible)
    virtual void scoreboardStates(uint8_t shift) override;
    virtual uint32_t getScoreboard(uint8_t index) const override;
    virtual void setScoreboard(uint32_t value, uint8_t index) override;
    
    // Button-aware scoreboard methods (for coverage testing)
    virtual void updateScoreboard(uint8_t pageId, uint8_t buttonId) override;
    virtual void updateScoreboard(uint8_t pageId) override;
    virtual void clearScoreboard() override;
    virtual uint32_t getScoreboard(uint8_t buttonIndex, uint8_t segmentIndex) const override;
    virtual void setScoreboard(uint32_t value, uint8_t buttonIndex, uint8_t segmentIndex) override;
    
    // ========================================================================
    // Interface Implementation - Debug and Utility Methods
    // ========================================================================
    
    virtual void printState(int16_t index, bool header = false) override;
    virtual void printState(struct state state, bool header = false) override;
    virtual void messageState(int16_t index) override;
    virtual void dumpTable(uint8_t type = 0) override;
    virtual void scanForDuplicateTransitions(bool verbose = false) override;
    
    // ========================================================================
    // Interface Implementation - Validation and Safety
    // ========================================================================
    
    virtual void enableValidation(bool enabled = true) override { _validationEnabled = enabled; }
    virtual bool isValidationEnabled() const override { return _validationEnabled; }
    virtual void enableWildcardDuplicateDetection(bool enabled = true) { _wildcardDuplicateDetection = enabled; }
    virtual bool isWildcardDuplicateDetectionEnabled() const { return _wildcardDuplicateDetection; }
    virtual void setDebugMode(bool enabled) override { _debugModeVerbose = enabled; }
    virtual bool getDebugMode() const override { return _debugModeVerbose; }
    virtual stateMachineStats getStatistics() const override { return _stats; }
    virtual void resetStatistics() override;
    
    // Comprehensive validation methods
    virtual validationResult validateStateMachine() const override;
    virtual validationResult validateConfiguration() const override;
    virtual bool isPageReachable(uint8_t pageId) const override;
    virtual bool hasDanglingStates() const override;
    virtual bool hasCircularDependencies() const override;
    
    // Table capacity queries
    virtual size_t getStateCount() const override;
    virtual size_t getTransitionCount() const override;
    virtual size_t getAvailableTransitions() const override;
    virtual size_t getAvailableStates() const override;
    virtual size_t getMaxTransitions() const override;
    virtual size_t getMaxStates() const override;
    
    // Error description
    virtual const char* getErrorDescription(validationResult errorCode) const override;
    
    // Clear/reset methods
    virtual void clearConfiguration() override;
    virtual void resetAllRuntime() override;
    virtual void clearTransitions() override;
    
    // ========================================================================
    // Interface Implementation - Menu Description Access
    // ========================================================================
    
    virtual const menuDescription* getMenuDescription(uint8_t menuId) const override;
    virtual const char* getMenuDescriptionString(uint8_t menuId) const override;
    virtual uint8_t getMenuType(uint8_t menuId) const override;
    virtual const char* getButtonDescription(uint8_t menuId, uint8_t button) const override;
    virtual const char* getButtonIcon(uint8_t menuId, uint8_t button) const override;
    virtual uint16_t getButtonEEAddress(uint8_t menuId, uint8_t button) const override;
    
    // ========================================================================
    // Interface Implementation - Testing Methods
    // ========================================================================
    
    virtual int16_t stressState(int16_t count, int16_t sdel, int16_t ldel, bool easy) override;
    
    // ========================================================================
    // Interface Implementation - Encoder Mode
    // ========================================================================
    
    virtual void setEncoderMode() override;
    virtual void resetEncoderMode() override;
    virtual int16_t getEncoderMode() override;
    
    // ========================================================================
    // Interface Implementation - Table Persistence (V6.0)
    // ========================================================================
    
    virtual bool saveTables(class iConfigProvider* config, 
                            const char* section = "stateMachine",
                            TableSource source = TableSource::MERGED) override;
    virtual int loadTables(class iConfigProvider* config,
                           const char* section = "stateMachine") override;
    virtual String tablesToJson(TableSource source = TableSource::MERGED) const override;
    virtual int tablesFromJson(const String& json) override;
    
private:
    // Helper methods for persistence - configManager native format
    void saveMenuToConfig(class iConfigProvider* config, const menuDescriptionRuntime& menu) const;
    void saveTransitionToConfig(class iConfigProvider* config, const stateTableRuntime& trans, int index) const;
    bool loadMenuFromConfig(class iConfigProvider* config, uint8_t menuId, menuDescriptionRuntime& menu) const;
    bool loadTransitionFromConfig(class iConfigProvider* config, int index, stateTableRuntime& trans) const;
    
    // Helper methods for JSON export/import
    String menuToJson(const menuDescriptionRuntime& menu) const;
    String transitionToJson(const stateTableRuntime& trans) const;
    bool menuFromJson(const String& json, menuDescriptionRuntime& menu) const;
    bool transitionFromJson(const String& json, stateTableRuntime& trans) const;
};

