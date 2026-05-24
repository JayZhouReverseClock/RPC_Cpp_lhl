#pragma once
#include "rpc/rpc_macros.h"

#define ICOUNTER_METHODS(ENTRY) \
    ENTRY(1, int, increment, 1, int, step) \
    ENTRY(2, int, get_value, 0)

RPC_DECLARE_INTERFACE(ICounter, "counter_service", ICOUNTER_METHODS)
