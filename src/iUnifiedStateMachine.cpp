/* ************************************************************************************
 * iUnifiedStateMachine.cpp
 ************************************************************************************
 * Copyright (c)       2016-2025 Peter K  Green            - pkg40@yahoo.com
 ************************************************************************************
 * Unified State Machine Interface Implementation
 * 
 * Static method implementations for the interface
 ************************************************************************************/
#include "iUnifiedStateMachine.hpp"

// Static method implementation
void iUnifiedStateMachine::logState(logCategory_t category, struct state menuState) {
    LOG_INFO(category, "menuState: page=%d, button=%d, event=%d, nextPage=%d, nextButton=%d, op1=%d, op2=%d, op3=%d, Action=%d",
             menuState.page, menuState.button, menuState.event,
             menuState.nextPage, menuState.nextButton,
             menuState.op1, menuState.op2, menuState.op3, menuState.Action);
}

