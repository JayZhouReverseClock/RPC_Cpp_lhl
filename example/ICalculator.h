#pragma once
#include "rpc/rpc_macros.h"

// Define the method list: ENTRY(code, RetType, FuncName, ArgCount, [ArgType, ArgName...])
#define ICALCULATOR_METHODS(ENTRY) \
    ENTRY(1, int, add,      2, int, a, int, b) \
    ENTRY(2, int, subtract, 2, int, a, int, b) \
    ENTRY(3, int, multiply, 2, int, a, int, b)

RPC_DECLARE_INTERFACE(ICalculator, "calculator_service", ICALCULATOR_METHODS)
