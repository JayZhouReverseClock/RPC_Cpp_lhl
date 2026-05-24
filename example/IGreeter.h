#pragma once
#include "rpc/rpc_macros.h"

#define IGREETER_METHODS(ENTRY) \
    ENTRY(1, int, greet, 1, int, id)

RPC_DECLARE_INTERFACE(IGreeter, "greeter_service", IGREETER_METHODS)
