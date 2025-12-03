# Unified State Machine API Design

## Overview

The unified state machine library uses an **interface-based design** that allows for multiple implementations while maintaining a consistent API. This enables:

1. **Default implementation** - The standard `unifiedStateMachine` class
2. **Alternate implementations** - Custom implementations with different algorithms or storage strategies
3. **Easy swapping** - Applications can switch implementations by changing the class name

## Architecture

```
iUnifiedStateMachine (Abstract Interface)
    ↑
    └── unifiedStateMachine (Default Implementation)
            └── Can be replaced with alternate implementations
```

## Interface Definition

The `iUnifiedStateMachine` abstract base class defines the complete API:

- **Initialization**: `Init()`, `InitRuntime()`, `InitHybrid()`
- **State Management**: `putState()`, `putPage()`, `putButton()`, etc.
- **Event Processing**: `eventState()`
- **Menu Access**: `getMenuDescription()`, `getButtonDescription()`, etc.
- **Validation**: `enableValidation()`, `isValidationEnabled()`
- **Statistics**: `getStatistics()`, `resetStatistics()`

## Using the Default Implementation

```cpp
#include <unifiedStateMachine.hpp>

// Use default implementation
unifiedStateMachine sm;
sm.Init(initialState, stateTable, len);
```

## Creating Alternate Implementations

To create an alternate implementation:

1. **Inherit from the interface**:
```cpp
#include <iUnifiedStateMachine.hpp>

class myCustomStateMachine : public iUnifiedStateMachine {
public:
    // Implement all pure virtual methods from iUnifiedStateMachine
    void Init(state initialState, 
              const stateTable* stateTable, uint16_t stateTableLen,
              const menuDescription* menuTable = nullptr, size_t menuTableLen = 0) override {
        // Custom initialization logic
    }
    
    // ... implement all other methods ...
};
```

2. **Use in application**:
```cpp
// Switch implementations by changing the class name
myCustomStateMachine sm;  // Instead of unifiedStateMachine
sm.Init(initialState, stateTable, len);
```

## Example: Optimized Implementation

```cpp
class optimizedStateMachine : public iUnifiedStateMachine {
private:
    // Use hash table for faster lookups
    std::unordered_map<uint32_t, int16_t> _transitionCache;
    
public:
    virtual uint16_t eventState(EVENT_t event, int16_t index, 
                                 uint8_t page, uint8_t button, uint8_t substate, 
                                 bool verbose = false) override {
        // Use hash table lookup instead of linear search
        uint32_t key = (page << 16) | (button << 8) | event;
        auto it = _transitionCache.find(key);
        if (it != _transitionCache.end()) {
            // Fast path: cached lookup
            return processCachedTransition(it->second);
        }
        // Fallback to standard search
        return standardSearch(event, index, page, button, substate, verbose);
    }
    
    // ... implement other methods ...
};
```

## Example: Memory-Efficient Implementation

```cpp
class compactStateMachine : public iUnifiedStateMachine {
private:
    // Use compressed storage format
    uint8_t* _compressedTable;
    size_t _compressedSize;
    
public:
    virtual void Init(state initialState, 
                      const stateTable* stateTable, uint16_t stateTableLen,
                      const menuDescription* menuTable = nullptr, size_t menuTableLen = 0) override {
        // Compress state table for memory-constrained environments
        _compressedSize = compressTable(stateTable, stateTableLen, &_compressedTable);
    }
    
    // ... implement other methods with decompression logic ...
};
```

## Benefits of Interface-Based Design

1. **Flexibility**: Easy to swap implementations
2. **Testing**: Can create mock implementations for unit testing
3. **Optimization**: Can create optimized implementations for specific use cases
4. **Backward Compatibility**: Existing code continues to work with default implementation
5. **Future-Proof**: New implementations can be added without changing application code

## Migration Path

1. **Phase 1**: Use default `unifiedStateMachine` implementation
2. **Phase 2**: Profile and identify bottlenecks
3. **Phase 3**: Create optimized implementation if needed
4. **Phase 4**: Switch to optimized implementation (minimal code changes)

## Interface Contract

All implementations must:

- **Maintain API compatibility**: Same method signatures
- **Preserve behavior**: Same functional behavior (may differ in performance)
- **Handle errors consistently**: Same error codes and validation results
- **Support all modes**: PROGMEM, runtime, and hybrid modes

## Notes

- The interface uses **pure virtual methods** - all must be implemented
- The default implementation (`unifiedStateMachine`) is fully functional
- Alternate implementations can optimize specific methods while maintaining API compatibility
- Static methods (like `logState()`) are implemented in the interface itself

