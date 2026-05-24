#pragma once

#include "rpc/BackProxy.h"
#include <unordered_map>
#include <mutex>

/**
 * ServiceRegistry - Global singleton managing the server-side driver connection
 * and service handle → BackProxy* routing table.
 *
 * All services registered within a single server process share the same
 * driver fd and mmap memory pool.
 */
class ServiceRegistry {
public:
    /** Get the global singleton instance. */
    static ServiceRegistry& instance();

    /**
     * Register a service with the driver and map its handle to a BackProxy.
     * On first call, opens /dev/lhl_ipc and mmaps the 1MB memory pool.
     *
     * @param name  Service name to register with the driver.
     * @param proxy BackProxy instance to handle requests for this service.
     * @return The assigned handle on success, negative errno on failure.
     */
    int registerService(const char* name, BackProxy* proxy);

    /**
     * Find a BackProxy by its driver-assigned handle.
     * @return Pointer to BackProxy, or nullptr if not found.
     */
    BackProxy* findByHandle(int handle);

    /**
     * Find the first registered BackProxy (convenience for single-service case).
     * @return Pointer to the first BackProxy, or nullptr.
     */
    BackProxy* findFirst();

    int fd() const { return fd_; }
    void* mmapBase() const { return mmap_base_; }

private:
    ServiceRegistry() = default;
    ~ServiceRegistry();

    /** Open driver and mmap memory pool (called once on first registerService). */
    int ensureInitialized();

    int fd_ = -1;
    void* mmap_base_ = nullptr;
    std::unordered_map<int, BackProxy*> service_map_;
    std::mutex mutex_;
};
