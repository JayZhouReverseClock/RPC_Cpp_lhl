#pragma once

/**
 * BackProxy - Server-side abstract base class for RPC services.
 *
 * Auto-generated stub classes (e.g., ICalculatorBackProxy) inherit from this
 * and implement onTransact() with a switch-case dispatch.
 * The user's business class then inherits the stub and implements pure virtual
 * business methods.
 */

struct ipc_payload;

class BackProxy {
public:
    virtual ~BackProxy() = default;

    /**
     * Core transaction handler. Called by IpcThread's server loop when a
     * request arrives. The generated stub class overrides this to dispatch
     * based on req->code.
     *
     * @param req   Pointer to request payload (in mmap shared memory, zero-copy read)
     * @param reply Pointer to reply payload (same page, Scheme A in-place write)
     */
    virtual void onTransact(const ipc_payload* req, ipc_payload* reply) = 0;
};
