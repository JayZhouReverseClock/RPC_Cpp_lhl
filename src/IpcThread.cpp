#include "rpc/IpcThread.h"
#include "rpc/ServiceRegistry.h"
#include "rpc/BackProxy.h"
#include "rpc/ipc_driver.h"

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <sys/epoll.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>

// Initialize static members
std::atomic<bool> IpcThread::s_running_{false};
std::thread IpcThread::s_reactor_thread_;
int IpcThread::s_epoll_fd_{-1};
std::unordered_map<int, FdHandler*> IpcThread::s_fd_handlers_;
std::mutex IpcThread::s_handlers_mutex_;

IpcThread& IpcThread::current()
{
    static thread_local IpcThread instance;
    return instance;
}

int IpcThread::transact(int fd, int handle,
                        const ipc_payload* req, size_t req_size,
                        ipc_payload* reply, size_t reply_buf_size)
{
    size_t buf_size = req_size > reply_buf_size ? req_size : reply_buf_size;
    void* buf = malloc(buf_size);
    if (!buf)
        return -1;

    memcpy(buf, req, req_size);

    struct ipc_send_args send_args;
    memset(&send_args, 0, sizeof(send_args));
    send_args.handle = handle;
    send_args.data = buf;
    send_args.size = req_size;

    int ret = ioctl(fd, IPC_SEND_REQUEST, &send_args);
    if (ret < 0) {
        perror("[RPC] IpcThread::transact: SEND_REQUEST failed");
        free(buf);
        return -1;
    }

    size_t copy_size = send_args.reply_size;
    if (copy_size > reply_buf_size)
        copy_size = reply_buf_size;

    memcpy(reply, buf, copy_size);
    free(buf);
    return 0;
}

// ======= Server-side =======

void IpcThread::registerFd(int fd, int thread_count)
{
    if (fd < 0) return;

    // Lazily initialize epoll fd
    if (s_epoll_fd_ == -1) {
        s_epoll_fd_ = epoll_create1(0);
        if (s_epoll_fd_ < 0) {
            perror("[RPC] registerFd: epoll_create1 failed");
            return;
        }
    }

    // Set the FD to non-blocking
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);

    // Create a new FdHandler for this FD
    FdHandler* handler = new FdHandler(fd);

    // Register FD to epoll
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN;
    ev.data.fd = fd;
    if (epoll_ctl(s_epoll_fd_, EPOLL_CTL_ADD, fd, &ev) < 0) {
        perror("[RPC] registerFd: epoll_ctl ADD failed");
        delete handler;
        return;
    }

    // Spawn dedicated worker threads
    for (int i = 0; i < thread_count; ++i) {
        handler->worker_threads.emplace_back(workerLoop, handler);
    }

    // Add to mapping table
    {
        std::lock_guard<std::mutex> lock(s_handlers_mutex_);
        s_fd_handlers_[fd] = handler;
    }

    printf("[RPC] Registered FD %d with %d dedicated worker threads\n", fd, thread_count);
}

void IpcThread::startLooper(int thread_count)
{
    auto& reg = ServiceRegistry::instance();
    int fd = reg.fd();
    if (fd < 0) {
        fprintf(stderr, "[RPC] IpcThread::startLooper: No services registered\n");
        return;
    }

    // Register the main service registry FD
    registerFd(fd, thread_count);

    s_running_.store(true);

    // Start Reactor thread
    s_reactor_thread_ = std::thread(reactorLoop);

    printf("[RPC] IpcThread: Looper started. Reactor listening on epoll_fd=%d, pid=%d\n",
           s_epoll_fd_, getpid());

    // Join Reactor thread
    if (s_reactor_thread_.joinable())
        s_reactor_thread_.join();

    // Join all handler worker threads
    std::vector<FdHandler*> handlers;
    {
        std::lock_guard<std::mutex> lock(s_handlers_mutex_);
        for (auto& pair : s_fd_handlers_) {
            handlers.push_back(pair.second);
        }
    }

    for (FdHandler* h : handlers) {
        for (auto& t : h->worker_threads) {
            if (t.joinable())
                t.join();
        }
    }

    // Clean up FdHandler heap allocations
    {
        std::lock_guard<std::mutex> lock(s_handlers_mutex_);
        for (auto& pair : s_fd_handlers_) {
            delete pair.second;
        }
        s_fd_handlers_.clear();
    }
}

void IpcThread::stopLooper()
{
    s_running_.store(false);

    std::lock_guard<std::mutex> lock(s_handlers_mutex_);
    for (auto& pair : s_fd_handlers_) {
        FdHandler* h = pair.second;
        h->running.store(false);
        h->queue_cv.notify_all();
    }
}

void IpcThread::reactorLoop()
{
    struct epoll_event events[10];
    while (s_running_.load()) {
        int nfds = epoll_wait(s_epoll_fd_, events, 10, 100); // 100ms timeout
        if (nfds < 0) {
            if (errno == EINTR)
                continue;
            perror("[RPC] Reactor: epoll_wait failed");
            break;
        }

        for (int i = 0; i < nfds; ++i) {
            int active_fd = events[i].data.fd;
            if (events[i].events & EPOLLIN) {
                // Find corresponding FdHandler
                FdHandler* handler = nullptr;
                {
                    std::lock_guard<std::mutex> lock(s_handlers_mutex_);
                    auto it = s_fd_handlers_.find(active_fd);
                    if (it != s_fd_handlers_.end()) {
                        handler = it->second;
                    }
                }

                if (handler) {
                    // Drain the active FD's request queue
                    while (s_running_.load()) {
                        struct ipc_request_info info;
                        memset(&info, 0, sizeof(info));
                        int ret = ioctl(active_fd, IPC_READ_REQUEST, &info);
                        if (ret < 0) {
                            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                                break; // Queue drained
                            }
                            perror("[RPC] Reactor: READ_REQUEST failed");
                            break;
                        }

                        // Push task specifically to this handler's dedicated queue
                        {
                            std::lock_guard<std::mutex> lock(handler->queue_mutex);
                            handler->task_queue.push(IpcTask{info.page_index, info.page_count, info.data_size, info.handle});
                        }
                        handler->queue_cv.notify_one();
                    }
                }
            }
        }
    }

    printf("[RPC] Reactor thread exiting\n");
}

void IpcThread::workerLoop(FdHandler* handler)
{
    auto& reg = ServiceRegistry::instance();
    void* mmap_base = reg.mmapBase();
    long tid = syscall(SYS_gettid);

    printf("[RPC] Dedicated Worker started for FD %d, pid=%d tid=%ld\n", handler->fd, getpid(), tid);

    while (handler->running.load()) {
        IpcTask task;
        {
            std::unique_lock<std::mutex> lock(handler->queue_mutex);
            handler->queue_cv.wait(lock, [handler] {
                return !handler->task_queue.empty() || !handler->running.load();
            });

            if (!handler->running.load() && handler->task_queue.empty())
                break;

            task = handler->task_queue.front();
            handler->task_queue.pop();
        }

        /* Locate request payload in mmap shared memory */
        ipc_payload* req = (ipc_payload*)((char*)mmap_base +
                            task.page_index * IPC_PAGE_SIZE);

        /* Find the BackProxy for this service handle */
        BackProxy* proxy = reg.findByHandle(task.handle);
        if (!proxy) {
            fprintf(stderr, "[RPC] Worker pid=%d tid=%ld: No BackProxy registered for handle=%d on FD %d\n",
                    getpid(), tid, task.handle, handler->fd);
            /* Reply with error to unblock the client */
            ipc_payload* reply = req;
            reply->code = -1;
            reply->arg_count = 0;

            struct ipc_reply_args reply_args;
            memset(&reply_args, 0, sizeof(reply_args));
            reply_args.page_index = task.page_index;
            reply_args.data = nullptr;
            reply_args.size = sizeof(ipc_payload);
            ioctl(handler->fd, IPC_SEND_REPLY, &reply_args);
            continue;
        }

        /* Dispatch to BackProxy::onTransact (Scheme A: reply in-place) */
        ipc_payload* reply = req;  // In-place reply
        proxy->onTransact(req, reply);

        /* Calculate reply size: header + args */
        size_t reply_size = sizeof(ipc_payload) + sizeof(int) * reply->arg_count;

        /* Send reply back to driver, waking up the client */
        struct ipc_reply_args reply_args;
        memset(&reply_args, 0, sizeof(reply_args));
        reply_args.page_index = task.page_index;
        reply_args.data = nullptr;  // Zero-copy: reply is already in mmap
        reply_args.size = reply_size;

        int ret = ioctl(handler->fd, IPC_SEND_REPLY, &reply_args);
        if (ret < 0) {
            perror("[RPC] Worker: SEND_REPLY failed");
        }
    }

    printf("[RPC] Worker thread exiting, tid=%ld for FD %d\n", tid, handler->fd);
}
