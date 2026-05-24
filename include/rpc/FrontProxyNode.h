#pragma once
#include <cstddef>

struct ipc_payload;

/**
 * FrontProxyNode - Client-side connection manager.
 *
 * Each FrontProxy instance holds a FrontProxyNode that manages the driver fd
 * and the target service handle. Provides the transfer() method that delegates
 * to IpcThread for the actual ioctl call.
 */
class FrontProxyNode {
public:
    /**
     * Opens /dev/lhl_ipc and resolves the service name to a handle.
     * @param service_name  The registered service name to connect to.
     */
    explicit FrontProxyNode(const char* service_name);
    ~FrontProxyNode();

    // Non-copyable, moveable
    FrontProxyNode(const FrontProxyNode&) = delete;
    FrontProxyNode& operator=(const FrontProxyNode&) = delete;

    /**
     * Send a request payload and synchronously wait for the reply.
     * Internally delegates to IpcThread::current().transact().
     *
     * @param req            Request payload to send.
     * @param req_size       Size of the request payload in bytes.
     * @param reply          Buffer to receive the reply payload.
     * @param reply_buf_size Size of the reply buffer in bytes.
     * @return 0 on success, negative errno on failure.
     */
    int transfer(const ipc_payload* req, size_t req_size,
                 ipc_payload* reply, size_t reply_buf_size);

    int handle() const { return handle_; }
    int fd() const { return fd_; }

private:
    int fd_;
    int handle_;
};
