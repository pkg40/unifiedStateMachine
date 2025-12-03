/* ************************************************************************************
 * logger.hpp - Stub for unit testing
 ************************************************************************************
 * Minimal stub for logger when running unit tests without full logging library
 ************************************************************************************/
#pragma once

#ifdef ARDUINO
    #include <Arduino.h>
#else
    #include <cstdint>
    #include <cstdio>
#endif

// Log levels
typedef enum {
    LOG_LEVEL_NONE = 0,
    LOG_LEVEL_CRITICAL = 1,
    LOG_LEVEL_ERROR = 2,
    LOG_LEVEL_WARN = 3,
    LOG_LEVEL_INFO = 4,
    LOG_LEVEL_DEBUG = 5,
    LOG_LEVEL_TRACE = 6
} logLevel_t;

// Log categories
typedef enum {
    LOG_CAT_SYSTEM = 0,
    LOG_CAT_MOTOR,
    LOG_CAT_WIFI,
    LOG_CAT_MQTT,
    LOG_CAT_DISPLAY,
    LOG_CAT_CONFIG,
    LOG_CAT_STATE,
    LOG_CAT_HANDLER,
    LOG_CAT_EEPROM,
    LOG_CAT_ESP_NOW,
    LOG_CAT_MAX = LOG_CAT_ESP_NOW + 2
} logCategory_t;

// Stub logging macros - do nothing in test builds
#define VLOG_CRITICAL(cat, ...)
#define VLOG_ERROR(cat, ...)
#define VLOG_WARN(cat, ...)
#define VLOG_INFO(cat, ...)
#define VLOG_DEBUG(cat, ...)
#define VLOG_TRACE(cat, ...)

#define LOG_CRITICAL(cat, ...)
#define LOG_ERROR(cat, ...)
#define LOG_WARN(cat, ...)
#define LOG_INFO(cat, ...)
#define LOG_DEBUG(cat, ...)
#define LOG_TRACE(cat, ...)

