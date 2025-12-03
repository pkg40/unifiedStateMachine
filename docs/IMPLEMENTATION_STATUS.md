# Unified State Machine - Implementation Status

## Overview

This library unifies the legacy `stateMachine` and improved `staticImprovedStateMachine` libraries, providing a single implementation that:

1. Uses legacy naming conventions (`menuDescriptionTable`, `menuTable`)
2. Supports PROGMEM tables (compile-time)
3. Supports runtime tables (dynamic)
4. Supports both simultaneously (hybrid mode)
5. Uses simple handler registry (ID-based, 0-255)
6. Includes safety features from improved version
7. **Provides extensible API** - Interface-based design allows alternate implementations

## Current Version: v1.0.0

**Released:** December 2024

## Implementation Status

### ✅ Completed

1. **Interface Definition** (`iUnifiedStateMachine.hpp`)
   - Abstract base class defining the complete API
   - Pure virtual methods for all functionality
   - Static utility methods
   - Enables alternate implementations

2. **Core Type Definitions** (`unifiedStateMachineTypes.h`)
   - Unified event types (EVENT_t)
   - State structures (state, stateTable)
   - Menu description structures (menuDescription)
   - Runtime table structures (stateTableRuntime, menuDescriptionRuntime)
   - Handler flags and macros
   - DONTCARE wildcard values (DONT_CARE_PAGE, DONT_CARE_BUTTON, DONT_CARE_EVENT)

3. **Default Implementation** (`unifiedStateMachine.hpp` & `.cpp`)
   - Inherits from `iUnifiedStateMachine` interface
   - Implements all virtual methods
   - Support for PROGMEM, runtime, and hybrid modes
   - Handler registry integration
   - Validation and safety features

4. **Comprehensive Validation**
   - `validateStateMachine()` / `validateConfiguration()`
   - `isPageReachable()`, `hasDanglingStates()`, `hasCircularDependencies()`
   - Duplicate transition detection with optional wildcard overlap checking
   - Detailed error codes via `validationResult` enum

5. **Table Capacity Queries**
   - `getStateCount()`, `getTransitionCount()`
   - `getAvailableTransitions()`, `getAvailableStates()`
   - `getMaxTransitions()`, `getMaxStates()`

6. **Statistics Tracking**
   - Total transitions, failed transitions, state changes
   - Action executions, validation errors
   - Timing statistics

7. **Button-Aware Scoreboard**
   - `updateScoreboard(pageID, buttonID)` - tracks per button
   - `clearScoreboard()` - clears all button scoreboards
   - `getScoreboard(buttonIndex, segmentIndex)` - button-aware access
   - Backward compatible with legacy single-button API

8. **Table Persistence API**
   - `saveTables()` / `loadTables()` via iConfigProvider
   - `tablesToJson()` / `tablesFromJson()` for export/import
   - Supports runtime table persistence

9. **Documentation**
   - API design guide (`API_DESIGN.md`)
   - Table persistence API (`TABLE_PERSISTENCE_API.md`)
   - Implementation status (this file)
   - Summary and README

10. **Comprehensive Test Suite**
    - 139 tests with 2064 assertions
    - Basic functionality tests
    - DONTCARE wildcard tests
    - Persistence tests
    - Statistics and scoreboard tests
    - Random/fuzz testing
    - PROGMEM and hybrid mode tests

### 🔄 Architecture

```
iUnifiedStateMachine (Abstract Interface)
    ↑
    └── unifiedStateMachine (Default Implementation)
            └── Can be replaced with alternate implementations
```

### 📋 Key Features

#### Interface-Based Design
- **Extensible**: Create alternate implementations by inheriting from `iUnifiedStateMachine`
- **Swappable**: Change implementations by changing the class name
- **Testable**: Can create mock implementations for unit testing
- **Future-proof**: New implementations don't require API changes

#### Default Implementation Features
- **PROGMEM mode**: Compile-time tables only (legacy behavior)
- **Runtime mode**: Dynamic tables only (new capability)
- **Hybrid mode**: Runtime tables searched first, then PROGMEM tables
- **Simple handlers**: ID-based registry (0-255)
- **Safety**: Optional validation with error reporting

## Creating Alternate Implementations

See [API_DESIGN.md](API_DESIGN.md) for detailed instructions on creating alternate implementations.

### Quick Example

```cpp
#include <iUnifiedStateMachine.hpp>

class myCustomStateMachine : public iUnifiedStateMachine {
public:
    // Implement all pure virtual methods
    void Init(state initialState, 
              const stateTable* stateTable, uint16_t stateTableLen,
              const menuDescription* menuTable = nullptr, size_t menuTableLen = 0) override {
        // Custom initialization
    }
    
    // ... implement all other methods ...
};
```

## Migration Notes

### From Legacy stateMachine

1. Replace `#include <statemachine.hpp>` with `#include <unifiedStateMachine.hpp>`
2. Replace `stateMachine` class with `unifiedStateMachine` class
3. Initialization remains the same: `Init(state, stateTable, len)`
4. Handler registry: Call `setHandlerRegistry(handlerBase*)` after initialization
5. All other API calls remain the same

### From staticImprovedStateMachine

1. Replace `#include <improvedStateMachine.hpp>` with `#include <unifiedStateMachine.hpp>`
2. Replace `improvedStateMachine` class with `unifiedStateMachine` class
3. Convert `pageDefinition` to `menuDescription` format
4. Convert `stateTransition` to `stateTable` format (or use runtime tables)
5. Handler registration: Use simple ID-based registry instead of function pointers

## GitHub Repository

The library is available as a standalone repository:
- **URL**: https://github.com/pkg40/unifiedStateMachine.git
- **Version**: v1.0.0

### Installation via PlatformIO

```ini
lib_deps = 
    https://github.com/pkg40/unifiedStateMachine.git#v1.0.0
```
