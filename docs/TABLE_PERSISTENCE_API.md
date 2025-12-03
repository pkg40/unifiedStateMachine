# State Machine Table Persistence API (V6.0)

## Overview

This API enables saving and loading state machine tables (menu descriptions and state transitions) to/from persistent storage using the `iConfigProvider` interface.

## Design Principles

1. **Leverage iConfigManager** - Uses existing JSON-based storage abstraction
2. **Source Selection** - Choose to save PROGMEM, RAM, or merged tables
3. **Load as Compile-Time** - Loaded tables replace runtime tables and act as new "base" definitions
4. **Backward Compatible** - Existing code continues to work unchanged

## API Design

### Enum: TableSource
```cpp
enum class TableSource : uint8_t {
    PROGMEM_ONLY = 0,    // Only compile-time (flash) tables
    RUNTIME_ONLY = 1,    // Only runtime (RAM) tables  
    MERGED = 2           // Both merged (runtime overrides PROGMEM duplicates)
};
```

### Interface Methods (iUnifiedStateMachine.hpp)

```cpp
// ========================================================================
// Table Persistence (V6.0)
// ========================================================================

// Save tables to storage via config provider
// - PROGMEM_ONLY: Saves original compile-time tables
// - RUNTIME_ONLY: Saves only dynamically added tables
// - MERGED: Saves unified view (runtime entries override PROGMEM for same menu/page IDs)
virtual bool saveTables(iConfigProvider* config, 
                        const char* section = "stateMachine",
                        TableSource source = TableSource::MERGED) = 0;

// Load tables from storage - replaces runtime tables
// Loaded tables become the new "base" definition
// Returns number of entries loaded, or -1 on error
virtual int loadTables(iConfigProvider* config,
                       const char* section = "stateMachine") = 0;

// Convenience: Get tables as JSON string (for debugging/export)
virtual String tablesToJson(TableSource source = TableSource::MERGED) const = 0;

// Convenience: Load tables from JSON string
virtual int tablesFromJson(const String& json) = 0;
```

## JSON Schema

### Config Section Structure
```json
{
  "stateMachine": {
    "version": "6.0",
    "menuCount": 2,
    "transitionCount": 5,
    "menus": "BASE64_OR_JSON_ARRAY",
    "transitions": "BASE64_OR_JSON_ARRAY"
  }
}
```

### Detailed Menu Description Format
```json
{
  "menus": [
    {
      "id": 15,
      "type": 6,
      "desc": "SETTINGS",
      "btn": [
        {"i": "v", "s": "EXIT", "e": 0},
        {"i": "z", "s": "IDLE", "e": 100},
        {"i": "w", "s": "ADJUST", "e": 0},
        {"i": "n", "s": "DEVICE", "e": 50},
        {"i": "$", "s": "WIFI", "e": 60},
        {"i": ";", "s": "CALIB", "e": 70}
      ]
    }
  ]
}
```

### Detailed Transition Format
```json
{
  "transitions": [
    {
      "p": 0, "b": 0, "e": 0,
      "np": 15, "nb": 0,
      "o1": 0, "o2": 100, "o3": 0, "a": 0
    }
  ]
}
```

### Compact Binary Option (for size-constrained storage)
For very large tables, use base64-encoded binary:
```json
{
  "menus_b64": "BASE64_ENCODED_BINARY_DATA",
  "transitions_b64": "BASE64_ENCODED_BINARY_DATA"
}
```

## Usage Examples

### Example 1: Save Current Tables
```cpp
#include <commonConfigManager.hpp>

// Save merged tables (runtime overrides PROGMEM)
if (SANDM.saveTables(&stateConfig, "stateMachine", TableSource::MERGED)) {
    stateConfig.saveConfig();  // Persist to flash
    LOG_INFO(LOG_CAT_STATE, "Tables saved successfully");
}
```

### Example 2: Save Only Runtime Additions
```cpp
// Save only dynamically added menus/transitions
SANDM.saveTables(&stateConfig, "runtime_tables", TableSource::RUNTIME_ONLY);
stateConfig.saveConfig();
```

### Example 3: Load Tables on Boot
```cpp
void setup() {
    // Initialize state machine with PROGMEM tables first
    SANDM.InitHybrid(menuState, &mStateTable[0], countof(mStateTable),
                     &menuDescriptionTable[0], countof(menuDescriptionTable),
                     64, 32);
    
    // Then load any saved runtime modifications
    int loaded = SANDM.loadTables(&stateConfig, "stateMachine");
    if (loaded > 0) {
        LOG_INFO(LOG_CAT_STATE, "Loaded %d entries from storage", loaded);
    }
}
```

### Example 4: Export for Debugging
```cpp
// Get tables as JSON string for serial output
String json = SANDM.tablesToJson(TableSource::MERGED);
Serial.println(json);
```

### Example 5: Import from External Source
```cpp
// Load from received JSON (e.g., from MQTT or web API)
String externalJson = getJsonFromNetwork();
int count = SANDM.tablesFromJson(externalJson);
if (count > 0) {
    SANDM.saveTables(&stateConfig);  // Persist the import
    stateConfig.saveConfig();
}
```

## Implementation Notes

### Serialization
1. Iterate through tables (PROGMEM with `memcpy_P`, RAM direct access)
2. Skip empty/placeholder entries when saving RUNTIME_ONLY
3. For MERGED, runtime entries override PROGMEM entries with same ID

### Deserialization  
1. Parse JSON into temporary `menuDescriptionRuntime` and `stateTableRuntime` arrays
2. Call `clearRuntimeTables()` first if replacing
3. Use `addPage()` and `addTransition()` to populate runtime tables
4. Loaded entries become part of runtime tables (queryable via normal API)

### Memory Considerations
- JSON parsing requires temporary memory (~2x data size)
- Consider streaming JSON parser for very large tables
- Base64 option reduces JSON overhead but adds decode step

### Error Handling
- Return count of successfully loaded entries
- Log warnings for malformed entries but continue
- Return -1 only for fatal errors (can't open file, parse failure)

## File Locations

Suggested default paths:
- `/stateMachine.json` - Main state machine tables
- `/menuTables.json` - Menu descriptions only
- `/transitions.json` - Transitions only

## Future Enhancements

1. **Differential Save** - Only save changes since last load
2. **Versioning** - Track schema version for migration
3. **Compression** - GZIP for large tables
4. **Validation** - Verify loaded tables don't create orphaned states


