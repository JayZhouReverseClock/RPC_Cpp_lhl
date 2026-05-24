#include "rpc/FrontProxyNode.h"
#include "rpc/IpcThread.h"
#include "rpc/ipc_driver.h"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

static constexpr const char* DEVICE_PATH = "/dev/lhl_ipc";

FrontProxyNode::FrontProxyNode(const char* service_name)
    : fd_(-1), handle_(-1)
{
    fd_ = open(DEVICE_PATH, O_RDWR);
    if (fd_ < 0) {
        perror("[RPC] FrontProxyNode: open device failed");
        return;
    }

    struct ipc_handle_args args;
    memset(&args, 0, sizeof(args));
    strncpy(args.name, service_name, IPC_MAX_NAME_LEN - 1);

    int ret = ioctl(fd_, IPC_GET_HANDLE, &args);
    if (ret < 0) {
        perror("[RPC] FrontProxyNode: GET_HANDLE failed");
        close(fd_);
        fd_ = -1;
        return;
    }

    handle_ = args.handle;
}

FrontProxyNode::~FrontProxyNode()
{
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
}

int FrontProxyNode::transfer(const ipc_payload* req, size_t req_size,
                             ipc_payload* reply, size_t reply_buf_size)
{
    if (fd_ < 0 || handle_ < 0)
        return -1;

    return IpcThread::current().transact(fd_, handle_, req, req_size,
                                         reply, reply_buf_size);
}
