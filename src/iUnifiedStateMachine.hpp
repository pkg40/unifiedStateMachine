/* ************************************************************************************
 * iUnifiedStateMachine.hpp
 ************************************************************************************
 * Copyright (c)       2016-2025 Peter K  Green            - pkg40@yahoo.com
 ************************************************************************************
 * Unified State Machine Interface
 * 
 * Abstract base class defining the API for unified state machine implementations.
 * This allows for alternate implementations (different algorithms, storage strategies, etc.)
 * while maintaining a consistent API.
 ************************************************************************************/
#pragma once

#include "unifiedStateMachineTypes.h"
#include <logger.hpp>
#include <cstdint>
#include <cstddef>

// Forward declaration
class baseHandler;

// ============================================================================
// Validation Results
// ============================================================================
enum validationResult {
    VALID = 0,
    SUCCESS = VALID,
    INVALID_PAGE_ID,
    INVALID_BUTTON_ID,
    INVALID_EVENT_ID,
    INVALID_TRANSITION,
    DUPLICATE_TRANSITION,
    DUPLICATE_PAGE,
    UNREACHABLE_PAGE,
    DANGLING_PAGE,
    UNDEFINED_STATE,
    CIRCULAR_DEPENDENCY,
    MAX_TRANSITIONS_EXCEEDED,
    MAX_PAGES_EXCEEDED
};

// ============================================================================
// Statistics Structure
// ============================================================================
struct stateMachineStats {
    uint32_t totalTransitions;
    uint32_t failedTransitions;
    uint32_t stateChanges;
    uint32_t actionExecutions;
    uint32_t validationErrors;
    uint32_t maxTransitionTime;
    uint32_t averageTransitionTime;
    uint32_t lastTransitionTime;
    
    stateMachineStats() 
        : totalTransitions(0), failedTransitions(0), stateChanges(0),
          actionExecutions(0), validationErrors(0), maxTransitionTime(0),
          averageTransitionTime(0), lastTransitionTime(0) {}
};

// ============================================================================
// Unified State Machine Interface (Abstract Base Class)
// ============================================================================
class iUnifiedStateMachine {
public:
    virtual ~iUnifiedStateMachine() = default;
    
    // ========================================================================
    // Initialization Methods
    // ========================================================================
    
    // Initialize with PROGMEM tables only (legacy mode)
    virtual void Init(state initialState, 
                      const stateTable* stateTable, uint16_t stateTableLen,
                      const menuDescription* menuTable = nullptr, size_t menuTableLen = 0) = 0;
    
    // Initialize with runtime tables only (dynamic mode)
    virtual void InitRuntime(state initialState, 
                             size_t stateTableCapacity = 64,
                             size_t menuTableCapacity = 32) = 0;
    
    // Initialize with both PROGMEM and runtime tables (hybrid mode)
    virtual void InitHybrid(state initialState,
                            const stateTable* progmemStateTable, uint16_t progmemStateTableLen,
                            const menuDescription* progmemMenuTable = nullptr, size_t progmemMenuTableLen = 0,
                            size_t runtimeStateTableCapacity = 64,
                            size_t runtimeMenuTableCapacity = 32) = 0;
    
    // Set handler registry
    virtual void setHandlerRegistry(baseHandler* registry) = 0;
    
    // ========================================================================
    // Runtime Table Management
    // ========================================================================
    
    // Convenience methods (matching improved state machine API)
    virtual validationResult addTransition(const stateTableRuntime& trans) = 0;
    virtual validationResult addPage(const menuDescriptionRuntime& menu) = 0;
    
    // Simplified addTransition with reasonable defaults (op1=0, op2=0, op3=0, action=0)
    virtual validationResult addTransition(uint8_t page, uint8_t button, EVENT_t event,
                                           uint8_t nextPage, uint8_t nextButton = 0,
                                           uint8_t op1 = 0, uint8_t op2 = 0,
                                           uint8_t op3 = 0, uint8_t action = 0) {
        stateTableRuntime trans;
        trans.page = page;
        trans.button = button;
        trans.event = event;
        trans.nextPage = nextPage;
        trans.nextButton = nextButton;
        trans.op1 = op1;
        trans.op2 = op2;
        trans.op3 = op3;
        trans.Action = action;
        return addTransition(trans);
    }
    
    // Alias for backward compatibility with unit tests
    virtual validationResult addState(const menuDescriptionRuntime& menu) { return addPage(menu); }
    
    // Explicit runtime methods (for clarity when needed)
    virtual validationResult addRuntimeTransition(const stateTableRuntime& trans) = 0;
    virtual validationResult addRuntimeMenu(const menuDescriptionRuntime& menu) = 0;
    virtual void clearRuntimeTables() = 0;
    
    // ========================================================================
    // State Management
    // ========================================================================
    
    virtual void Reset() = 0;
    virtual void putState(state newState, bool verbose = false) = 0;
    virtual void putPage(uint8_t page, bool verbose = false) = 0;
    virtual void putButton(uint8_t button, bool verbose = false) = 0;
    virtual void putLastPage() = 0;
    virtual void putLastButton() = 0;
    virtual uint16_t forceState(uint8_t page, uint8_t button) = 0;
    
    // ========================================================================
    // State Queries
    // ========================================================================
    
    virtual struct state getState() const = 0;
    virtual struct state getLastState() const = 0;
    virtual uint8_t getStatePage() const = 0;
    virtual uint8_t getStateButton() const = 0;
    virtual uint8_t getLastStatePage() const = 0;
    virtual uint8_t getLastStateButton() const = 0;
    
    // ========================================================================
    // Event Processing (Main Entry Point)
    // ========================================================================
    
    virtual uint16_t eventState(EVENT_t event, int16_t index, uint8_t page, uint8_t button, bool verbose = false) = 0;
    
    // ========================================================================
    // Scoreboard Methods
    // ========================================================================
    
    // Legacy scoreboard methods (segment-only, backward compatible)
    virtual void scoreboardStates(uint8_t shift) = 0;
    virtual uint32_t getScoreboard(uint8_t index) const = 0;
    virtual void setScoreboard(uint32_t value, uint8_t index) = 0;
    
    // Button-aware scoreboard methods (for coverage testing)
    virtual void updateScoreboard(uint8_t pageId, uint8_t buttonId) = 0;
    virtual void updateScoreboard(uint8_t pageId) = 0;  // Overload for button 0
    virtual void clearScoreboard() = 0;
    virtual uint32_t getScoreboard(uint8_t buttonIndex, uint8_t segmentIndex) const = 0;
    virtual void setScoreboard(uint32_t value, uint8_t buttonIndex, uint8_t segmentIndex) = 0;
    
    // ========================================================================
    // Debug and Utility Methods
    // ========================================================================
    
    virtual void printState(int16_t index, bool header = false) = 0;
    virtual void printState(struct state state, bool header = false) = 0;
    virtual void messageState(int16_t index) = 0;
    virtual void dumpTable(uint8_t type = 0) = 0;
    virtual void scanForDuplicateTransitions(bool verbose = false) = 0;
    
    // Static utility method (implemented in interface, can be overridden)
    static void logState(logCategory_t category, struct state menuState);
    
    // ========================================================================
    // Validation and Safety
    // ========================================================================
    
    virtual void enableValidation(bool enabled = true) = 0;
    virtual bool isValidationEnabled() const = 0;
    virtual void setDebugMode(bool enabled) = 0;
    virtual bool getDebugMode() const = 0;
    virtual stateMachineStats getStatistics() const = 0;
    virtual void resetStatistics() = 0;
    
    // Comprehensive validation methods
    virtual validationResult validateStateMachine() const = 0;
    virtual validationResult validateConfiguration() const = 0;  // Alias for validateStateMachine
    virtual bool isPageReachable(uint8_t pageId) const = 0;
    virtual bool hasDanglingStates() const = 0;
    virtual bool hasCircularDependencies() const = 0;
    
    // Table capacity queries
    virtual size_t getStateCount() const = 0;
    virtual size_t getTransitionCount() const = 0;
    virtual size_t getAvailableTransitions() const = 0;
    virtual size_t getAvailableStates() const = 0;
    virtual size_t getMaxTransitions() const = 0;
    virtual size_t getMaxStates() const = 0;
    
    // Error description
    virtual const char* getErrorDescription(validationResult errorCode) const = 0;
    
    // Clear/reset methods
    virtual void clearConfiguration() = 0;
    virtual void resetAllRuntime() = 0;
    virtual void clearTransitions() = 0;
    
    // ========================================================================
    // Menu Description Access Methods
    // ========================================================================
    
    virtual const menuDescription* getMenuDescription(uint8_t menuId) const = 0;
    virtual const char* getMenuDescriptionString(uint8_t menuId) const = 0;
    virtual uint8_t getMenuType(uint8_t menuId) const = 0;
    virtual const char* getButtonDescription(uint8_t menuId, uint8_t button) const = 0;
    virtual const char* getButtonIcon(uint8_t menuId, uint8_t button) const = 0;
    virtual uint16_t getButtonEEAddress(uint8_t menuId, uint8_t button) const = 0;
    
    // ========================================================================
    // Testing Methods
    // ========================================================================
    
    virtual int16_t stressState(int16_t count, int16_t sdel, int16_t ldel, bool easy) = 0;
    
    // ========================================================================
    // Encoder Mode (if needed)
    // ========================================================================
    
    virtual void setEncoderMode() = 0;
    virtual void resetEncoderMode() = 0;
    virtual int16_t getEncoderMode() = 0;
    
    // ========================================================================
    // Table Persistence (V6.0)
    // ========================================================================
    // Save/load state machine tables to/from storage via iConfigProvider
    // See docs/TABLE_PERSISTENCE_API.md for detailed usage
    
    enum class TableSource : uint8_t {
        PROGMEM_ONLY = 0,    // Only compile-time (flash) tables
        RUNTIME_ONLY = 1,    // Only runtime (RAM) tables  
        MERGED = 2           // Both merged (runtime overrides PROGMEM duplicates)
    };
    
    // Save tables to config provider
    // Returns true on success
    virtual bool saveTables(class iConfigProvider* config, 
                            const char* section = "stateMachine",
                            TableSource source = TableSource::MERGED) = 0;
    
    // Load tables from config provider - adds to runtime tables
    // Returns number of entries loaded, or -1 on error
    virtual int loadTables(class iConfigProvider* config,
                           const char* section = "stateMachine") = 0;
    
    // Get tables as JSON string (for debugging/export)
    virtual String tablesToJson(TableSource source = TableSource::MERGED) const = 0;
    
    // Load tables from JSON string - adds to runtime tables
    // Returns number of entries loaded, or -1 on error
    virtual int tablesFromJson(const String& json) = 0;
};

