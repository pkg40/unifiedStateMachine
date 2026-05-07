# unifiedStateMachine — User Guide

## Overview

`unifiedStateMachine` merges the original `stateMachine` library and the improved `staticImprovedStateMachine` into one library that:

- Retains **legacy naming** (`menuDescriptionTable`, `menuTable`, `stateTable`) for easy migration
- Supports both **PROGMEM** (compile-time) and **RAM** (runtime-defined) transition tables
- Provides an **interface-based design** (`iUnifiedStateMachine`) so alternate implementations can be swapped without changing call sites
- Adds optional **validation and error reporting**

---

## Migration from stateMachine

Existing code that uses the older `stateMachine` library requires minimal changes:

1. Replace `#include <statemachine.hpp>` with `#include <unifiedStateMachine.hpp>`
2. Replace `stateMachine sm;` with `unifiedStateMachine sm;`
3. Remove any `LONG_STATE_TABLE` guards (not supported; use `DONT_CARE` enums instead of wildcard extension fields)
4. Remove `substate` fields from table entries (removed in unified version; reserved for future use)

---

## Defining the State Table

```cpp
// In menuTables.h or equivalent
#include <unifiedStateMachine.hpp>

// PROGMEM table (preferred for large tables)
const stateTable myTable[] PROGMEM = {
  //  curPg curBtn  event         nxtPg nxtBtn  handler           op1  op2  op3
  {   0,    0,    eventUP,        0,    1,    HANDLER_NOP,        0,   0,   0  },
  {   0,    1,    eventDOWN,      0,    0,    HANDLER_NOP,        0,   0,   0  },
  {   0,    0,    eventSET,       1,    0,    HANDLER_DISPLAY,    0,   0,   0  },
};
```

Use `DONT_CARE` enum values for wildcard matching:

```cpp
{  DONT_CARE_PAGE, DONT_CARE_BTN, eventBACK, 0, 0, HANDLER_HOME, 0, 0, 0 },
```

---

## Initialisation

```cpp
#include <unifiedStateMachine.hpp>

unifiedStateMachine sm;
state initialState = { 0, 0 };   // page=0, button=0 (no substate)

sm.Init(initialState, myTable, sizeof(myTable)/sizeof(myTable[0]));
sm.setHandlerRegistry(&myHandlerDispatcher);
```

---

## Registering Handlers

The handler registry is a class or function that maps handler IDs to executable actions:

```cpp
class MyHandlers : public iHandlerRegistry {
public:
    void dispatch(uint8_t handler, int8_t op1, int8_t op2, int8_t op3) override {
        switch (handler) {
            case HANDLER_DISPLAY: redrawPage(); break;
            case HANDLER_ADJ:     adjustValue(op1); break;
            case HANDLER_SAVE:    saveConfig(); break;
            default: break;
        }
    }
};

MyHandlers myHandlerDispatcher;
sm.setHandlerRegistry(&myHandlerDispatcher);
```

---

## Processing Events

```cpp
void loop() {
    EVENT_t event = getInput();   // eventNONE, eventUP, eventDOWN, eventSET …

    if (event != eventNONE) {
        uint8_t page, button;
        sm.getState(page, button);

        uint16_t idx = sm.eventState(event, page, button, false);
        if (idx != 0xFFFF) {
            sm.actionState(idx, false);   // fires handler, advances state
        }
    }
}
```

---

## Runtime (RAM) Tables

Add dynamic menu entries at runtime without recompiling:

```cpp
stateTable runtimeEntry = { 2, 0, eventSET, 3, 0, HANDLER_DYNAMIC, 0, 0, 0 };
sm.addRuntimeEntry(runtimeEntry);
```

PROGMEM table is searched first; runtime entries are searched second.

---

## Validation

Enable validation to detect table errors during development:

```cpp
auto errors = sm.validate();
for (auto& e : errors) {
    Serial.println(e.message.c_str());
}
```

Disable validation in production builds to reduce code size.

---

## Interface-Based Design

Swap implementations without changing call sites:

```cpp
iUnifiedStateMachine* sm = new unifiedStateMachine();
// Or: iUnifiedStateMachine* sm = new optimizedStateMachine();

sm->Init(initialState, myTable, len);
sm->setHandlerRegistry(&myHandlers);
```

See [docs/API_DESIGN.md](docs/API_DESIGN.md) for creating custom implementations.

---

## Key Differences from stateMachine

| Feature | stateMachine | unifiedStateMachine |
|---------|-------------|---------------------|
| Substate field | Yes (3rd state field) | Removed |
| LONG_STATE_TABLE | Optional | Removed (use DONT_CARE) |
| Runtime tables | No | Yes |
| Validation | No | Optional |
| Interface | Concrete class | iUnifiedStateMachine |

---

## Troubleshooting

| Symptom | Cause | Fix |
|---------|-------|-----|
| `eventState()` returns `0xFFFF` | No matching row | Check page/button/event in table; use `validate()` |
| Handler never called | `setHandlerRegistry()` not called | Register dispatcher before first event |
| PROGMEM read crash | Table not declared `const ... PROGMEM` | Add `const` and `PROGMEM` to table declaration |
| Wildcard match fails | Wrong DONT_CARE value | Check `unifiedStateMachineTypes.h` for correct enum |
