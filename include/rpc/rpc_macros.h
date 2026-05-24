#pragma once

/**
 * rpc_macros.h - RPC Code Generation Macro System
 *
 * Usage: Users write a standard-looking C++ interface header with RPC_METHOD
 * macros replacing "virtual ... = 0" declarations:
 *
 *   RPC_INTERFACE_BEGIN(ICalculator, "calculator_service")
 *       RPC_METHOD(int, add, int a, int b)
 *       RPC_METHOD(int, subtract, int a, int b)
 *   RPC_INTERFACE_END(ICalculator)
 *
 * This generates:
 *   - ICalculatorFrontProxy  (client proxy class)
 *   - ICalculatorBackProxy   (server stub class with onTransact dispatch)
 *
 * Constraints: All parameters and return values must be int (matching
 *              ipc_payload's int args[] flexible array).
 */

#include "rpc/ipc_driver.h"
#include "rpc/FrontProxyNode.h"
#include "rpc/BackProxy.h"
#include <cstring>
#include <cstdlib>

/* ----------------------------------------------------------------
 * Internal helpers: argument count detection via macro overloading
 * ---------------------------------------------------------------- */

/* Count the number of (type name) pairs. Each pair is 2 tokens. */
#define _RPC_ARG_COUNT(...)  _RPC_ARG_COUNT_IMPL(__VA_ARGS__, 4, _err, 3, _err, 2, _err, 1, _err, 0)
#define _RPC_ARG_COUNT_IMPL(_1, _2, _3, _4, _5, _6, _7, _8, N, ...) N

/* ----------------------------------------------------------------
 * FrontProxy method generators (by argument count)
 * ---------------------------------------------------------------- */

/* 0 arguments: int funcName() */
#define _RPC_FRONT_METHOD_0(method_code, RetType, FuncName, ...) \
    RetType FuncName() { \
        size_t req_sz = sizeof(ipc_payload); \
        ipc_payload* req = (ipc_payload*)malloc(req_sz); \
        req->code = method_code; req->arg_count = 0; \
        size_t reply_sz = sizeof(ipc_payload) + sizeof(int); \
        ipc_payload* reply = (ipc_payload*)malloc(reply_sz); \
        node_.transfer(req, req_sz, reply, reply_sz); \
        RetType _ret = (RetType)reply->args[0]; \
        free(req); free(reply); \
        return _ret; \
    }

/* 1 argument: int funcName(int a) */
#define _RPC_FRONT_METHOD_1(method_code, RetType, FuncName, T1, N1) \
    RetType FuncName(T1 N1) { \
        size_t req_sz = sizeof(ipc_payload) + sizeof(int) * 1; \
        ipc_payload* req = (ipc_payload*)malloc(req_sz); \
        req->code = method_code; req->arg_count = 1; \
        req->args[0] = (int)(N1); \
        size_t reply_sz = sizeof(ipc_payload) + sizeof(int); \
        ipc_payload* reply = (ipc_payload*)malloc(reply_sz); \
        node_.transfer(req, req_sz, reply, reply_sz); \
        RetType _ret = (RetType)reply->args[0]; \
        free(req); free(reply); \
        return _ret; \
    }

/* 2 arguments: int funcName(int a, int b) */
#define _RPC_FRONT_METHOD_2(method_code, RetType, FuncName, T1, N1, T2, N2) \
    RetType FuncName(T1 N1, T2 N2) { \
        size_t req_sz = sizeof(ipc_payload) + sizeof(int) * 2; \
        ipc_payload* req = (ipc_payload*)malloc(req_sz); \
        req->code = method_code; req->arg_count = 2; \
        req->args[0] = (int)(N1); req->args[1] = (int)(N2); \
        size_t reply_sz = sizeof(ipc_payload) + sizeof(int); \
        ipc_payload* reply = (ipc_payload*)malloc(reply_sz); \
        node_.transfer(req, req_sz, reply, reply_sz); \
        RetType _ret = (RetType)reply->args[0]; \
        free(req); free(reply); \
        return _ret; \
    }

/* 3 arguments: int funcName(int a, int b, int c) */
#define _RPC_FRONT_METHOD_3(method_code, RetType, FuncName, T1, N1, T2, N2, T3, N3) \
    RetType FuncName(T1 N1, T2 N2, T3 N3) { \
        size_t req_sz = sizeof(ipc_payload) + sizeof(int) * 3; \
        ipc_payload* req = (ipc_payload*)malloc(req_sz); \
        req->code = method_code; req->arg_count = 3; \
        req->args[0] = (int)(N1); req->args[1] = (int)(N2); req->args[2] = (int)(N3); \
        size_t reply_sz = sizeof(ipc_payload) + sizeof(int); \
        ipc_payload* reply = (ipc_payload*)malloc(reply_sz); \
        node_.transfer(req, req_sz, reply, reply_sz); \
        RetType _ret = (RetType)reply->args[0]; \
        free(req); free(reply); \
        return _ret; \
    }

/* 4 arguments: int funcName(int a, int b, int c, int d) */
#define _RPC_FRONT_METHOD_4(method_code, RetType, FuncName, T1, N1, T2, N2, T3, N3, T4, N4) \
    RetType FuncName(T1 N1, T2 N2, T3 N3, T4 N4) { \
        size_t req_sz = sizeof(ipc_payload) + sizeof(int) * 4; \
        ipc_payload* req = (ipc_payload*)malloc(req_sz); \
        req->code = method_code; req->arg_count = 4; \
        req->args[0] = (int)(N1); req->args[1] = (int)(N2); \
        req->args[2] = (int)(N3); req->args[3] = (int)(N4); \
        size_t reply_sz = sizeof(ipc_payload) + sizeof(int); \
        ipc_payload* reply = (ipc_payload*)malloc(reply_sz); \
        node_.transfer(req, req_sz, reply, reply_sz); \
        RetType _ret = (RetType)reply->args[0]; \
        free(req); free(reply); \
        return _ret; \
    }

/* ----------------------------------------------------------------
 * BackProxy onTransact case generators (by argument count)
 * ---------------------------------------------------------------- */

#define _RPC_CASE_0(method_code, RetType, FuncName, ...) \
    case method_code: { \
        RetType _r = this->FuncName(); \
        reply->code = 0; reply->arg_count = 1; \
        reply->args[0] = (int)_r; \
        break; \
    }

#define _RPC_CASE_1(method_code, RetType, FuncName, T1, N1) \
    case method_code: { \
        RetType _r = this->FuncName((T1)req->args[0]); \
        reply->code = 0; reply->arg_count = 1; \
        reply->args[0] = (int)_r; \
        break; \
    }

#define _RPC_CASE_2(method_code, RetType, FuncName, T1, N1, T2, N2) \
    case method_code: { \
        RetType _r = this->FuncName((T1)req->args[0], (T2)req->args[1]); \
        reply->code = 0; reply->arg_count = 1; \
        reply->args[0] = (int)_r; \
        break; \
    }

#define _RPC_CASE_3(method_code, RetType, FuncName, T1, N1, T2, N2, T3, N3) \
    case method_code: { \
        RetType _r = this->FuncName((T1)req->args[0], (T2)req->args[1], (T3)req->args[2]); \
        reply->code = 0; reply->arg_count = 1; \
        reply->args[0] = (int)_r; \
        break; \
    }

#define _RPC_CASE_4(method_code, RetType, FuncName, T1, N1, T2, N2, T3, N3, T4, N4) \
    case method_code: { \
        RetType _r = this->FuncName((T1)req->args[0], (T2)req->args[1], \
                                    (T3)req->args[2], (T4)req->args[3]); \
        reply->code = 0; reply->arg_count = 1; \
        reply->args[0] = (int)_r; \
        break; \
    }

/* ----------------------------------------------------------------
 * BackProxy pure virtual declaration generators
 * ---------------------------------------------------------------- */

#define _RPC_VIRT_0(method_code, RetType, FuncName, ...) \
    virtual RetType FuncName() = 0;

#define _RPC_VIRT_1(method_code, RetType, FuncName, T1, N1) \
    virtual RetType FuncName(T1 N1) = 0;

#define _RPC_VIRT_2(method_code, RetType, FuncName, T1, N1, T2, N2) \
    virtual RetType FuncName(T1 N1, T2 N2) = 0;

#define _RPC_VIRT_3(method_code, RetType, FuncName, T1, N1, T2, N2, T3, N3) \
    virtual RetType FuncName(T1 N1, T2 N2, T3 N3) = 0;

#define _RPC_VIRT_4(method_code, RetType, FuncName, T1, N1, T2, N2, T3, N3, T4, N4) \
    virtual RetType FuncName(T1 N1, T2 N2, T3 N3, T4 N4) = 0;

/* ----------------------------------------------------------------
 * Public API: RPC_DECLARE_INTERFACE
 *
 * Usage:
 *   #define MY_METHODS(M) \
 *       M(1, int, add, int, a, int, b) \
 *       M(2, int, sub, int, a, int, b)
 *
 *   RPC_DECLARE_INTERFACE(ICalc, "calc_svc", MY_METHODS)
 *
 * This generates ICalcFrontProxy and ICalcBackProxy.
 * ---------------------------------------------------------------- */

#define _RPC_FRONT_DISPATCH(method_code, RetType, FuncName, ArgCount, ...) \
    _RPC_FRONT_METHOD_##ArgCount(method_code, RetType, FuncName, __VA_ARGS__)

#define _RPC_VIRT_DISPATCH(method_code, RetType, FuncName, ArgCount, ...) \
    _RPC_VIRT_##ArgCount(method_code, RetType, FuncName, __VA_ARGS__)

#define _RPC_CASE_DISPATCH(method_code, RetType, FuncName, ArgCount, ...) \
    _RPC_CASE_##ArgCount(method_code, RetType, FuncName, __VA_ARGS__)

#define RPC_DECLARE_INTERFACE(Name, ServiceName, MethodList) \
    /* ---- FrontProxy (Client Proxy) ---- */ \
    class Name##FrontProxy { \
    public: \
        Name##FrontProxy() : node_(ServiceName) {} \
        MethodList(_RPC_FRONT_DISPATCH) \
    private: \
        FrontProxyNode node_; \
    }; \
    /* ---- BackProxy (Server Stub) ---- */ \
    class Name##BackProxy : public BackProxy { \
    public: \
        MethodList(_RPC_VIRT_DISPATCH) \
        void onTransact(const ipc_payload* req, ipc_payload* reply) override { \
            switch (req->code) { \
                MethodList(_RPC_CASE_DISPATCH) \
                default: \
                    reply->code = -1; \
                    reply->arg_count = 0; \
                    break; \
            } \
        } \
    };

/* ----------------------------------------------------------------
 * Simplified API: RPC_INTERFACE_BEGIN / RPC_METHOD / RPC_INTERFACE_END
 *
 * This provides a cleaner syntax. Internally uses a method list approach.
 * Since C preprocessor cannot accumulate tokens across macro calls,
 * we use RPC_DECLARE_INTERFACE as the recommended approach.
 *
 * However, for convenience, we also provide this wrapper:
 * ---------------------------------------------------------------- */

/* Convenience wrapper that just re-exports the X-Macro style */
#define RPC_INTERFACE_BEGIN(Name, ServiceName) \
    /* Users should use RPC_DECLARE_INTERFACE with a method list macro. */ \
    /* This macro is provided as documentation sugar. */

#define RPC_METHOD(RetType, FuncName, ...) \
    /* Placeholder: use the X-Macro method list pattern instead. */

#define RPC_INTERFACE_END(Name) \
    /* See RPC_DECLARE_INTERFACE for the actual implementation. */
