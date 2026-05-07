/* ************************************************************************************
 * unifiedStateMachineTypes.h
 ************************************************************************************
 * Copyright (c)       2016-2025 Peter K  Green            - pkg40@yahoo.com
 ************************************************************************************
 * Unified State Machine Type Definitions
 * 
 * This file unifies types from both legacy and improved state machine libraries,
 * using legacy naming conventions for easier migration.
 ************************************************************************************/
#pragma once

#include <Arduino.h>
#include <cstdint>
#include <initializer_list>  // V6.0: For menuDescriptionRuntime constructor

// ============================================================================
// Event Types
// ============================================================================
// Note: EVENT_t enum values are defined by the application, not the library.
// The library machinery works with any EVENT_t values. This is a minimal
// example - applications should define their own event enums.
enum EVENT_t : uint16_t {
    eventDOWN, eventRIGHT, eventLEFT, eventNONE, eventUP,
    eventMAX = eventUP
};  // Note: eventUP is not legal input to statemachine

constexpr int8_t eventStrLEN = 12;
const char PROGMEM eventString[][eventStrLEN] = {
    "buttonDown", "rotRight", "rotLeft", "eventNONE", "eventUP", "XXX"
};

// ============================================================================
// State Structure
// ============================================================================
// Runtime state representation (unpacked, for easy manipulation)
// Note: substate/nextSubstate fields kept for initialization compatibility but are unused
struct state {
    uint8_t page;
    uint8_t button;
    uint8_t substate;      // Reserved/unused (kept for initialization compatibility)
    uint8_t event;
    uint8_t nextPage;
    uint8_t nextButton;
    uint8_t nextSubstate;  // Reserved/unused (kept for initialization compatibility)
    uint8_t op1;
    uint8_t op2;
    uint8_t op3;
    uint8_t Action;
};

// ============================================================================
// State Table - Bit-packed union for PROGMEM storage
// ============================================================================
// Compact 64-bit format for efficient flash storage
// Don't-care matching is handled via DONT_CARE_PAGE, DONT_CARE_BUTTON, DONT_CARE_EVENT values
// Note: substate/nextSubstate bits are reserved/unused (were never used, removed from API)
union stateTable {
    struct {
        uint32_t page : 7;          // Maximum 127 pages (use DONT_CARE_PAGE for wildcard)
        uint32_t button : 3;        // Maximum 8 buttons (use DONT_CARE_BUTTON for wildcard)
        uint32_t substate : 1;      // Reserved/unused (kept for initialization compatibility)
        uint32_t event : 6;         // Maximum 63 events (use DONT_CARE_EVENT for wildcard)
        uint32_t nextPage : 7;      // Maximum 127 pages
        uint32_t nextButton : 3;    // Maximum 8 buttons
        uint32_t nextSubstate : 1;  // Reserved/unused (kept for initialization compatibility)
        uint32_t : 0;               // Start new unsigned int

        uint32_t _op1 : 8;          // Maximum 255 op1
        uint32_t _op2 : 8;          // Maximum 255 op2
        uint32_t _op3 : 8;          // Maximum 255 op3
        uint32_t _Action : 8;       // Maximum 255 Action Handlers
    };
    struct {
        uint8_t q0;
        uint8_t q1;
        uint8_t q2;
        uint8_t q3;
        uint8_t op1;
        uint8_t op2;
        uint8_t op3;
        uint8_t Action;
    };
    struct {
        uint16_t h0;
        uint16_t h1;
        uint16_t h2;
        uint16_t h3;
    };
    struct {
        uint32_t value;
        uint32_t value1;
    };
    uint64_t longValue;
};

// ============================================================================
// Menu Description Table
// ============================================================================
// Note: menuType values, button descriptions, and EEPROM addresses are
// application-specific. The library provides the machinery to store and
// retrieve this data, but the actual values are defined by the application.
struct menuDescription {
    uint8_t menu;           // Menu ID (page ID) - application-defined
    uint8_t menuType;       // Menu template type - application-defined enum
    const char* desc;       // Menu description string - application-provided
    struct buttonDesc {
        const char* icon;           // Button icon string - application-provided
        const char* string;         // Button label string - application-provided
        uint16_t eeAddress;         // EEPROM address - application-defined type
    } buttonDesc[6];        // Up to 6 buttons per menu
};

// ============================================================================
// Bit Field Sizes and DONTCARE Values
// ============================================================================
// Bit field sizes for state table (change these if struct changes)
#define SM_PAGE_BITS     7
#define SM_BUTTON_BITS   3
#define SM_EVENT_BITS    6

// DONTCARE wildcard values - max value representable in each bit field
// These automatically adjust if bit field sizes change
#define DONT_CARE_PAGE   ((1 << SM_PAGE_BITS) - 1)     // 127 for 7 bits
#define DONT_CARE_BUTTON ((1 << SM_BUTTON_BITS) - 1)   // 7 for 3 bits
#define DONT_CARE_EVENT  ((1 << SM_EVENT_BITS) - 1)    // 63 for 6 bits

// ============================================================================
// Limits and Constants
// ============================================================================
// Note: SM_MAX values represent the maximum USABLE value (DONTCARE is reserved)
enum stateMachineLimit_t : uint8_t {
    SM_MAX_BUTTONS = (1 << SM_BUTTON_BITS) - 2,  // 6 for 3 bits (7 is DONTCARE)
    SM_MAX_PAGES = (1 << SM_PAGE_BITS) - 2,      // 126 for 7 bits (127 is DONTCARE)
    SM_MAX_EVENTS = (1 << SM_EVENT_BITS) - 2,    // 62 for 6 bits (63 is DONTCARE)
    SM_MAX_OP1 = 255,
    SM_MAX_OP2 = 255,
    SM_MAX_OP3 = 255,
    SM_MAX_ACTIONS = 255
};

// Scoreboard configuration constants
#ifndef SM_SCOREBOARD_SEGMENT_SIZE
    #define SM_SCOREBOARD_SEGMENT_SIZE 32
#endif

#ifndef SM_SCOREBOARD_NUM_SEGMENTS
    #define SM_SCOREBOARD_NUM_SEGMENTS 4
#endif

#ifndef SM_MAX_BUTTONS_PER_PAGE
    #define SM_MAX_BUTTONS_PER_PAGE 6
#endif

// ============================================================================
// Handler Flags
// ============================================================================
// Note: Handler flags are application-specific. These are common flags used
// by many applications, but applications may define their own flag values.
// The library machinery simply passes op3 to handlers - flag interpretation
// is handled by the application's handler code.
#define VERBOSE_HANDLER_FLAG 0x80  // Bit 7: Enable verbose logging
#define REBOOT_FLAG 0x40           // Bit 6: Reboot flag
#define COMMIT 0x20                // Bit 5: Commit/save config flag
#define STORE_EECONFIGSP_FLAG 0x10 // Bit 4: store SP to config
#define STORE_DEVICESP_FLAG 0x08  // Bit 3: store SP to device
#define STRING_FLAG 0x04           // Bit 2: display string in subWLL

#define SAVE_CONFIG_FLAG COMMIT
#define S_FLAG    SAVE_CONFIG_FLAG

#define V_FLAG    VERBOSE_HANDLER_FLAG
#define R_FLAG    REBOOT_FLAG
#define C_FLAG    COMMIT
#define E_FLAG    STORE_EECONFIGSP_FLAG

#define VR_FLAG   (V_FLAG | R_FLAG)
#define VC_FLAG   (V_FLAG | C_FLAG)
#define VE_FLAG   (V_FLAG | E_FLAG)
#define RC_FLAG   (R_FLAG | C_FLAG)
#define RE_FLAG   (R_FLAG | E_FLAG)
#define CE_FLAG   (C_FLAG | E_FLAG)

#define VRC_FLAG  (V_FLAG | R_FLAG | C_FLAG)
#define VRE_FLAG  (V_FLAG | R_FLAG | E_FLAG)
#define VCE_FLAG  (V_FLAG | C_FLAG | E_FLAG)
#define VRCE_FLAG (V_FLAG | R_FLAG | C_FLAG | E_FLAG)

#define HAS_SAVE_CONFIG_FLAG(op3)     ((op3) & C_FLAG)
#define HAS_COMMIT_FLAG(op3)          ((op3) & C_FLAG)
#define HAS_VERBOSE_HANDLER_FLAG(op3) ((op3) & V_FLAG)
#define HAS_REBOOT_FLAG(op3)          ((op3) & R_FLAG)
#define HAS_EE_FLAG(op3)              ((op3) & E_FLAG)
#define CLEAR_HANDLER_FLAGS(op3)      ((op3) & ~(C_FLAG | V_FLAG | R_FLAG | E_FLAG))

#define EXTRACT_FLAGS(op3)                        \
    bool saveConfig = HAS_SAVE_CONFIG_FLAG(op3);  \
    bool commitFlag = HAS_COMMIT_FLAG(op3);        \
    bool verboseFlag = HAS_VERBOSE_HANDLER_FLAG(op3); \
    bool rebootFlag = HAS_REBOOT_FLAG(op3);        \
    bool eeFlag = HAS_EE_FLAG(op3);                \
    int nakedOp3 = CLEAR_HANDLER_FLAGS(op3);

// Helper macro for saving config and rebooting (requires EXTRACT_FLAGS to be called first)
#define SAVE_CONFIG_AND_REBOOT() \
do{\
  if (saveConfig) {\
    SAVEM_s(); SAVEM_w();\
    VLOG_INFO(LOG_CAT_HANDLER, "Configuration saved ");\
  }\
  if (rebootFlag) { PUTM_s("runtime", "reboot", "1"); }\
} while(0);

// ============================================================================
// Application-Specific Handler Operation Constants
// ============================================================================
// Note: These are application-specific constants used in state tables.
// Applications should define their own values, but these common ones are
// provided for compatibility with legacy code.
enum handlerOp1_t { 
    OP1_0 = 0, OP1_1 = 1, OP1_2 = 2,
    UNUSED = 0, NONE = 0,
    DAYMODE = 0, NIGHTMODE = 1, HIGHCONTRAST = 2,
    MUTE = 0, UNMUTE = 1, TOGGLE_MUTE = 0xff,
    FALSE = 0, TRUE = 1, TOGGLE_BOOL = 0xff,
    REBOOT = 0, POWER_OFF = 1, SAVE_CONFIG = 2,
    FLAG_OFF = 3, FLAG_ON = 4, FLAG_TOGGLE = 0xff,
    LDEV = 0, LSP = 1, STRING = 2, VALUE = 255,
    RESET = 0, SET = 1, TOGGLE_ENABLE = 0xff,
    OP1_3 = 3, OP1_4 = 4, OP1_5 = 5, OP1_6 = 6, OP1_7 = 7,
    OP1_8 = 8, OP1_9 = 9, OP1_10 = 10, OP1_11 = 11, OP1_12 = 12,
    OP1_13 = 13, OP1_14 = 14, OP1_15 = 15
};
enum handlerOp2_t { OP2_0 = 0, OP2_1 = 1 };
enum handlerOp3_t { OP3_0 = 0, OP3_1 = 1 };
enum inputDirection_t { RIGHTY = 0, LEFTY = 1, TOGGLE_DIR = 0xff };

// ============================================================================
// Runtime State Table Entry (unpacked, for dynamic tables)
// ============================================================================
// This is used for runtime-generated tables (RAM storage)
// Note: substate/nextSubstate fields removed - were never used
struct stateTableRuntime {
    uint8_t page;
    uint8_t button;
    EVENT_t event;
    uint8_t nextPage;
    uint8_t nextButton;
    uint8_t op1;
    uint8_t op2;
    uint8_t op3;
    uint8_t Action;
    
    // Constructor for easy initialization
    stateTableRuntime() 
        : page(0), button(0), event(eventNONE),
          nextPage(0), nextButton(0),
          op1(0), op2(0), op3(0), Action(0) {}
    
    // Constructor from PROGMEM stateTable
    stateTableRuntime(const stateTable& progmemEntry) {
        page = progmemEntry.page;
        button = progmemEntry.button;
        // substate bit ignored (reserved/unused)
        event = static_cast<EVENT_t>(progmemEntry.event);
        nextPage = progmemEntry.nextPage;
        nextButton = progmemEntry.nextButton;
        // nextSubstate bit ignored (reserved/unused)
        op1 = progmemEntry.op1;
        op2 = progmemEntry.op2;
        op3 = progmemEntry.op3;
        Action = progmemEntry.Action;
    }
};

// ============================================================================
// Runtime Menu Description Entry (unpacked, for dynamic tables)
// ============================================================================
// Helper struct for button description initialization
struct buttonDescInit {
    const char* icon;
    const char* string;
    uint16_t eeAddress;
};

struct menuDescriptionRuntime {
    uint8_t menu;
    uint8_t menuType;
    const char* desc;
    struct buttonDesc {
        const char* icon;
        const char* string;
        uint16_t eeAddress;
    } buttonDesc[6];
    
    // Default constructor
    menuDescriptionRuntime() 
        : menu(0), menuType(0), desc(nullptr) {
        for (int i = 0; i < 6; i++) {
            buttonDesc[i].icon = nullptr;
            buttonDesc[i].string = nullptr;
            buttonDesc[i].eeAddress = 0;
        }
    }
    
    // V6.0: Full initialization constructor for clean single-line definitions
    // Usage: menuDescriptionRuntime menu = {MENUNAME, TYPE, "desc", {{icon, str, addr}, ...}};
    menuDescriptionRuntime(uint8_t m, uint8_t type, const char* d,
                           std::initializer_list<buttonDescInit> buttons)
        : menu(m), menuType(type), desc(d) {
        int i = 0;
        for (const auto& btn : buttons) {
            if (i < 6) {
                buttonDesc[i].icon = btn.icon;
                buttonDesc[i].string = btn.string;
                buttonDesc[i].eeAddress = btn.eeAddress;
                i++;
            }
        }
        // Initialize remaining buttons to empty
        for (; i < 6; i++) {
            buttonDesc[i].icon = "";
            buttonDesc[i].string = "";
            buttonDesc[i].eeAddress = 0;
        }
    }
    
    // Constructor from PROGMEM menuDescription
    menuDescriptionRuntime(const menuDescription& progmemEntry) {
        menu = progmemEntry.menu;
        menuType = progmemEntry.menuType;
        desc = progmemEntry.desc;
        for (int i = 0; i < 6; i++) {
            buttonDesc[i].icon = progmemEntry.buttonDesc[i].icon;
            buttonDesc[i].string = progmemEntry.buttonDesc[i].string;
            buttonDesc[i].eeAddress = progmemEntry.buttonDesc[i].eeAddress;
        }
    }
};

