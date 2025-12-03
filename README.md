# Unified State Machine Library

This library unifies the legacy `stateMachine` library and the improved `staticImprovedStateMachine` library, providing:

1. **Legacy naming conventions** - Uses `menuDescriptionTable` and `menuTable` (not PageTable/transitionTable)
2. **PROGMEM + Runtime support** - Can use compile-time PROGMEM tables, runtime tables, or both
3. **Simple handler registry** - Retains the straightforward handler ID approach from legacy
4. **Safety features** - Incorporates validation and error reporting from improved version
5. **Backward compatibility** - Existing code using legacy library should work with minimal changes
6. **Extensible API** - Interface-based design allows for alternate implementations

## Key Design Decisions

- **Naming**: Uses legacy names (`menuDescriptionTable`, `menuTable`, `stateTable`) for easier migration
- **Tables**: Supports both PROGMEM (compile-time) and RAM (runtime) tables, searched in order
- **Handlers**: Simple ID-based registry (0-255), no function pointers or complex factories
- **Validation**: Optional validation with detailed error reporting (can be disabled for performance)
- **Interface-based**: Abstract `iUnifiedStateMachine` interface allows for alternate implementations
- **Library vs Application**: Library provides machinery; application provides specialization (events, pages, handlers, enums)
- **No LONG_STATE_TABLE**: Removed unused LONG_STATE_TABLE support; don't-care functionality uses DONT_CARE enums
- **No substate**: Removed unused substate fields; bits reserved for future use if needed

## Architecture

The library uses an **interface-based design**:

- `iUnifiedStateMachine` - Abstract base class defining the API
- `unifiedStateMachine` - Default implementation (standard behavior)
- Alternate implementations can inherit from `iUnifiedStateMachine` for custom algorithms or optimizations

See [API_DESIGN.md](docs/API_DESIGN.md) for details on creating alternate implementations.

## Migration Path

1. Copy existing `menuDescriptionTable` and `menuTable` definitions
2. Initialize unified state machine with PROGMEM tables
3. Optionally add runtime tables for dynamic menu generation
4. Register handlers using simple ID-based registry

## Usage

```cpp
#include <unifiedStateMachine.hpp>

// Use default implementation
unifiedStateMachine sm;
sm.Init(initialState, stateTable, len);
sm.setHandlerRegistry(&myHandler);

// Or use alternate implementation (if available)
// optimizedStateMachine sm;  // Custom implementation
// sm.Init(initialState, stateTable, len);
```

