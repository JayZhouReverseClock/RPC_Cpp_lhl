#pragma once
#include "rpc/rpc_macros.h"

#define IMATHEXT_METHODS(ENTRY) \
    ENTRY(1, int, power,  2, int, base, int, exp) \
    ENTRY(2, int, modulo, 2, int, a, int, b)

RPC_DECLARE_INTERFACE(IMathExt, "math_ext_service", IMATHEXT_METHODS)
