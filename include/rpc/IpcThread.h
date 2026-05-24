#pragma once

#include <atomic>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <unordered_map>

struct ipc_payload;

struct IpcTask {
    int page_index;
    int page_count;
    size_t data_size;
    int handle;
};

// Each FD has its own dedicated queue, mutex, condition variable, and worker thread pool
struct FdHandler {
    int fd;
    std::queue<IpcTask> task_queue;
    std::mutex queue_mutex;
    std::condition_variable queue_cv;
    std::vector<std::thread> worker_threads;
    std::atomic<bool> running{true};

    FdHandler(int fd) : fd(fd) {}
};

/**
 * IpcThread - Unified IPC communication thread.
 *
 * Client-side: thread_local singleton, provides transact() for synchronous
 *              ioctl(SEND_REQUEST) + blocking wait.
 *
 * Server-side: Reactor (epoll) + Dynamic Dedicated Thread Pool pattern.
 *              Allows registering multiple FDs dynamically. Each FD is assigned
 *              a dedicated queue and pool of worker threads to avoid wrong-FD wakeups.
 */
class IpcThread {
public:
    // ======= Client-side =======

    /** Get the thread-local IpcThread singleton. */
    static IpcThread& current();

    /**
     * Send a request and synchronously block until the server replies.
     */
    int transact(int fd, int handle,
                 const ipc_payload* req, size_t req_size,
                 ipc_payload* reply, size_t reply_buf_size);

    // ======= Server-side =======

    /**
     * Dynamically register a file descriptor to monitor and process,
     * assigning a dedicated pool of worker threads.
     *
     * @param fd           File descriptor to monitor.
     * @param thread_count Number of dedicated worker threads for this fd.
     */
    static void registerFd(int fd, int thread_count);

    /**
     * Start the server event loop.
     * Blocks the calling thread (joins reactor and workers).
     *
     * @param thread_count Default number of threads to spawn for the main service registry fd.
     */
    static void startLooper(int thread_count = 1);

    /** Signal reactor and all FdHandlers to stop. */
    static void stopLooper();

private:
    IpcThread() = default;

    /** Reactor thread loop. */
    static void reactorLoop();

    /** Single worker thread loop, processing tasks for a specific handler. */
    static void workerLoop(FdHandler* handler);

    static std::atomic<bool> s_running_;
    static std::thread s_reactor_thread_;
    static int s_epoll_fd_;

    static std::unordered_map<int, FdHandler*> s_fd_handlers_;
    static std::mutex s_handlers_mutex_;
};
