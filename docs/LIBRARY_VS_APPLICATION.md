# Library vs Application Separation

## Overview

The unified state machine library provides **machinery** for state machine operation. All **specialization** (events, pages, buttons, handlers, enums) is defined by the application.

## What the Library Provides (Machinery)

The library provides:

1. **State machine engine** - Table searching, state transitions, event processing
2. **Storage mechanisms** - PROGMEM and runtime table support
3. **Handler dispatch** - Calls `handlerBase::runHandler(handlerID, op1, op2, op3)`
4. **Validation framework** - Optional validation with error reporting
5. **Statistics** - Transition counting, timing, error tracking
6. **Scoreboard** - State visit tracking
7. **Debug utilities** - Table dumping, state printing

## What the Application Provides (Specialization)

The application defines:

1. **Event types** - `EVENT_t` enum values (eventDOWN, eventRIGHT, etc.)
2. **Page/Menu IDs** - Page identifiers (MENU_t enum or uint8_t values)
3. **Button IDs** - Button identifiers (0-7 typically)
4. **Handler IDs** - Handler registry IDs (0-255)
5. **Handler implementations** - Actual handler functions
6. **Menu descriptions** - Menu names, button labels, icons
7. **State tables** - Transition definitions (from state + event → to state)
8. **Handler flags** - op3 flag meanings (VERBOSE, COMMIT, etc.)
9. **Menu types** - Template types (ONExONE, TWOxTWO, etc.)

## Example: Library Machinery

```cpp
// Library provides the machinery
unifiedStateMachine sm;
sm.Init(initialState, stateTable, len);
sm.setHandlerRegistry(&myHandler);

// Library searches tables and dispatches handlers
uint16_t mask = sm.eventState(eventRIGHT, 0, page, button, 0, false);
```

## Example: Application Specialization

```cpp
// Application defines events
enum EVENT_t : uint16_t {
    eventDOWN = 0,
    eventRIGHT = 1,
    eventLEFT = 2,
    eventNONE = 3,
    eventUP = 4,
    eventMAX = eventUP
};

// Application defines pages
enum MENU_t : uint8_t {
    MAINMENU = 0,
    SETTINGSMENU = 1,
    // ... more pages
};

// Application defines handlers
class myHandler : public handlerBase {
    bool runHandler(int handlerID, int op1, int op2, int op3) override {
        switch(handlerID) {
            case HANDLER_LOAD: return handlerLoad(op1, op2, op3);
            case HANDLER_STORE: return handlerStore(op1, op2, op3);
            // ... more handlers
        }
    }
};

// Application defines state tables
const stateTable PROGMEM myStateTable[] = {
    {MAINMENU, 0, eventRIGHT, MAINMENU, 1, 0, 0, 0, 0, HANDLER_NOP},
    {MAINMENU, 1, eventLEFT, MAINMENU, 0, 0, 0, 0, 0, HANDLER_NOP},
    // ... more transitions
};
```

## Key Points

1. **Library is generic** - Works with any event/page/button/handler IDs
2. **Application provides meaning** - Defines what each ID represents
3. **Handler flags are application-specific** - Library passes op3 to handlers, application interprets flags
4. **Menu types are application-specific** - Library stores menuType, application uses it for display
5. **EEPROM addresses are application-specific** - Library stores eeAddress, application uses it for config

## Benefits of This Separation

1. **Reusability** - Same library can be used by different applications
2. **Flexibility** - Applications can define their own event/page/handler schemes
3. **Testability** - Library can be tested independently of application logic
4. **Maintainability** - Clear separation of concerns

## Migration Note

When migrating from legacy code:
- Keep application-specific definitions (events, pages, handlers)
- Replace library machinery (stateMachine → unifiedStateMachine)
- Application code remains largely unchanged

