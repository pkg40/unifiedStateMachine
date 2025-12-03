#pragma once

#if __has_include("config/src/compat/native_arduino_compat.hpp")
    #include "config/src/compat/native_arduino_compat.hpp"
#elif __has_include("../config/src/compat/native_arduino_compat.hpp")
    #include "../config/src/compat/native_arduino_compat.hpp"
#else
    #error "native_arduino_compat.hpp requires config/src/compat/native_arduino_compat.hpp"
#endif

