# Unified State Machine - Changes from Legacy

## Removed Features

### LONG_STATE_TABLE Support
- **Removed**: All `#ifdef LONG_STATE_TABLE` conditional compilation
- **Removed**: `pageX`, `buttonX`, `subX`, `eventX` wildcard fields
- **Reason**: Never used; don't-care functionality handled by `DONT_CARE_PAGE`, `DONT_CARE_BUTTON`, `DONT_CARE_EVENT` enums

### Substate Support
- **Removed**: `substate` and `nextSubstate` fields from `state` struct
- **Removed**: `substate` and `nextSubstate` from `stateTableRuntime` struct
- **Removed**: `putSubstate()`, `getStateSubstate()`, `putLastSubstate()` methods
- **Removed**: `substate` parameter from `forceState()` and `eventState()` methods
- **Removed**: Substate matching from transition search logic
- **Reason**: Never used; intended for rising/falling edge transitions but not necessary
- **Note**: Bit fields in `stateTable` union are reserved (2 bits available for future use)

## API Changes

### Method Signatures

**Before (legacy):**
```cpp
uint16_t eventState(EVENT_t event, int16_t index, uint8_t page, uint8_t button, uint8_t substate, bool verbose);
uint16_t forceState(uint8_t page, uint8_t button, uint8_t substate);
void putSubstate(uint8_t substate, bool verbose);
uint8_t getStateSubstate() const;
void putLastSubstate();
```

**After (unified):**
```cpp
uint16_t eventState(EVENT_t event, int16_t index, uint8_t page, uint8_t button, bool verbose);
uint16_t forceState(uint8_t page, uint8_t button);
// putSubstate, getStateSubstate, putLastSubstate removed
```

### State Structure

**Before:**
```cpp
struct state {
    uint8_t page;
    uint8_t button;
    uint8_t substate;      // REMOVED
    uint8_t event;
    uint8_t nextPage;
    uint8_t nextButton;
    uint8_t nextSubstate;  // REMOVED
    // ... op1, op2, op3, Action
};
```

**After:**
```cpp
struct state {
    uint8_t page;
    uint8_t button;
    uint8_t event;
    uint8_t nextPage;
    uint8_t nextButton;
    // ... op1, op2, op3, Action
};
```

## Migration Notes

When migrating from legacy code:

1. **Remove substate parameters** from `eventState()` calls:
   ```cpp
   // Before
   sm.eventState(eventRIGHT, 0, page, button, 0, false);
   
   // After
   sm.eventState(eventRIGHT, 0, page, button, false);
   ```

2. **Remove substate parameters** from `forceState()` calls:
   ```cpp
   // Before
   sm.forceState(page, button, 0);
   
   // After
   sm.forceState(page, button);
   ```

3. **Remove substate method calls**:
   ```cpp
   // Before
   sm.putSubstate(0);
   uint8_t ss = sm.getStateSubstate();
   sm.putLastSubstate();
   
   // After
   // These methods no longer exist
   ```

4. **State table entries**: The bit fields in PROGMEM `stateTable` union still have reserved bits where substate/nextSubstate were, but they're not accessible via the API. Existing PROGMEM tables will continue to work (bits will be ignored).

## Benefits

- **Simpler API**: Fewer methods and parameters
- **Cleaner code**: No unused fields cluttering the state structure
- **Reserved bits**: 2 bits available in `stateTable` union for future use if needed
- **Backward compatible**: Existing PROGMEM tables continue to work (substate bits ignored)

