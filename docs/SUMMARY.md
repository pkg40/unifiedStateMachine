# Unified State Machine Library - Summary

## Version: v1.0.0

A unified state machine library that combines the best of both legacy and improved state machine implementations.

## Key Files

1. **`src/unifiedStateMachineTypes.h`**
   - Unified type definitions using legacy naming
   - Supports both PROGMEM (bit-packed) and runtime (unpacked) structures
   - DONTCARE wildcard values for flexible matching
   - Handler flags and macros from legacy

2. **`src/iUnifiedStateMachine.hpp`**
   - Abstract interface defining the complete API
   - Enables alternate implementations and testing

3. **`src/unifiedStateMachine.hpp` & `.cpp`**
   - Main class definition and implementation
   - Three initialization modes: PROGMEM-only, runtime-only, hybrid
   - Simple handler registry integration
   - Safety features from improved version

4. **`README.md`** - Overview and design decisions
5. **`docs/`** - Detailed documentation

## Key Features

### ✅ Legacy Naming Conventions
- Uses `menuDescriptionTable` (not PageTable)
- Uses `menuTable` / `stateTable` (not transitionTable)
- Maintains compatibility with existing code

### ✅ PROGMEM + Runtime Support
- **PROGMEM mode**: Compile-time tables only (legacy behavior)
- **Runtime mode**: Dynamic tables only (new capability)
- **Hybrid mode**: Runtime tables searched first, then PROGMEM tables

### ✅ DONTCARE Wildcard Matching
- `DONT_CARE_PAGE` - Match any page
- `DONT_CARE_BUTTON` - Match any button
- `DONT_CARE_EVENT` - Match any event
- Optional duplicate detection for overlapping wildcards

### ✅ Simple Handler Registry
- ID-based (0-255) - no function pointers or factories
- Integrates with existing baseHandler system
- Calls `baseHandler::runHandler(handlerID, op1, op2, op3)`

### ✅ Safety Features from Improved Version
- Optional validation (can be disabled for performance)
- Error reporting and statistics
- Duplicate transition detection
- Page reachability checking

### ✅ Table Persistence
- Save/load runtime tables via iConfigProvider
- JSON export/import for debugging and external tools

### ✅ Comprehensive Test Suite
- 139 tests with 2064 assertions
- Covers all functionality including edge cases

## Usage Example

```cpp
#include <unifiedStateMachine.hpp>
#include <baseHandler.hpp>

// Existing PROGMEM tables
extern const stateTable PROGMEM myStateTable[];
extern const menuDescription PROGMEM myMenuTable[];

// Initialize with PROGMEM tables (legacy mode)
unifiedStateMachine sm;
state initialState = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
sm.Init(initialState, myStateTable, sizeof(myStateTable)/sizeof(myStateTable[0]),
        myMenuTable, sizeof(myMenuTable)/sizeof(myMenuTable[0]));

// Set handler registry
sm.setHandlerRegistry(&myHandlerInstance);

// Process events
uint16_t mask = sm.eventState(eventRIGHT, -1, sm.getStatePage(), sm.getStateButton(), false);
```

## Hybrid Mode Example

```cpp
// Initialize with PROGMEM tables plus runtime capacity
state initialState = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
sm.InitHybrid(initialState, myStateTable, tableLen,
              myMenuTable, menuLen,
              64,   // runtime transition capacity
              32);  // runtime menu capacity

// Add runtime transitions (searched before PROGMEM)
sm.addTransition(1, 0, eventDOWN, 2, 0);

// Add runtime menu pages
menuDescriptionRuntime newPage;
newPage.menu = 50;
newPage.menuType = 3;
newPage.desc = "DynamicPage";
sm.addPage(newPage);
```

## GitHub Repository

- **URL**: https://github.com/pkg40/unifiedStateMachine.git
- **Version**: v1.0.0

### Installation via PlatformIO

```ini
lib_deps = 
    https://github.com/pkg40/unifiedStateMachine.git#v1.0.0
```

## Notes

- Handler execution requires `baseHandler` to be available at link time
- Runtime tables are searched before PROGMEM tables (first match wins)
- Validation can be disabled for performance-critical applications
- All legacy API methods are preserved for backward compatibility
