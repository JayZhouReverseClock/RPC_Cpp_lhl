#include "rpc/ServiceRegistry.h"
#include "rpc/ipc_driver.h"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

static constexpr const char* DEVICE_PATH = "/dev/lhl_ipc";
static constexpr size_t MEM_SIZE = IPC_MAX_PAGES * IPC_PAGE_SIZE; // 1MB

ServiceRegistry& ServiceRegistry::instance()
{
    static ServiceRegistry inst;
    return inst;
}

ServiceRegistry::~ServiceRegistry()
{
    if (mmap_base_ && mmap_base_ != MAP_FAILED) {
        munmap(mmap_base_, MEM_SIZE);
        mmap_base_ = nullptr;
    }
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
}

int ServiceRegistry::ensureInitialized()
{
    if (fd_ >= 0)
        return 0;  // Already initialized

    fd_ = open(DEVICE_PATH, O_RDWR);
    if (fd_ < 0) {
        perror("[RPC] ServiceRegistry: open device failed");
        return -1;
    }

    mmap_base_ = mmap(nullptr, MEM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
    if (mmap_base_ == MAP_FAILED) {
        perror("[RPC] ServiceRegistry: mmap failed");
        close(fd_);
        fd_ = -1;
        mmap_base_ = nullptr;
        return -1;
    }

    printf("[RPC] ServiceRegistry: Driver opened (fd=%d), mmap at %p\n", fd_, mmap_base_);
    return 0;
}

int ServiceRegistry::registerService(const char* name, BackProxy* proxy)
{
    std::lock_guard<std::mutex> lock(mutex_);

    int ret = ensureInitialized();
    if (ret < 0)
        return ret;

    struct ipc_register_args args;
    memset(&args, 0, sizeof(args));
    strncpy(args.name, name, IPC_MAX_NAME_LEN - 1);

    ret = ioctl(fd_, IPC_REGISTER_SERVICE, &args);
    if (ret < 0) {
        perror("[RPC] ServiceRegistry: REGISTER_SERVICE failed");
        return -1;
    }

    service_map_[args.handle] = proxy;
    printf("[RPC] ServiceRegistry: Registered '%s' with handle=%d\n", name, args.handle);
    return args.handle;
}

BackProxy* ServiceRegistry::findByHandle(int handle)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = service_map_.find(handle);
    if (it != service_map_.end())
        return it->second;
    return nullptr;
}

BackProxy* ServiceRegistry::findFirst()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (service_map_.empty())
        return nullptr;
    return service_map_.begin()->second;
}
