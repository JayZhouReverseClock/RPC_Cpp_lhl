#include "rpc/IpcThread.h"
#include "rpc/ServiceRegistry.h"
#include "IMathExt.h"
#include "ICounter.h"

#include <cstdio>
#include <unistd.h>
#include <sys/syscall.h>

class MathExtService : public IMathExtBackProxy {
public:
    int power(int base, int exp) override {
        long tid = syscall(SYS_gettid);
        printf("[Server2 pid=%d tid=%ld] MathExt::power(%d, %d)\n", getpid(), tid, base, exp);
        int res = 1;
        for (int i = 0; i < exp; ++i) {
            res *= base;
        }
        return res;
    }

    int modulo(int a, int b) override {
        long tid = syscall(SYS_gettid);
        printf("[Server2 pid=%d tid=%ld] MathExt::modulo(%d, %d)\n", getpid(), tid, a, b);
        if (b == 0) return 0;
        return a % b;
    }
};

class CounterService : public ICounterBackProxy {
public:
    int increment(int step) override {
        long tid = syscall(SYS_gettid);
        value_ += step;
        printf("[Server2 pid=%d tid=%ld] Counter::increment(%d) -> new value=%d\n", getpid(), tid, step, value_);
        return value_;
    }

    int get_value() override {
        long tid = syscall(SYS_gettid);
        printf("[Server2 pid=%d tid=%ld] Counter::get_value() -> %d\n", getpid(), tid, value_);
        return value_;
    }

private:
    int value_ = 0;
};

int main() {
    printf("[Server2 pid=%d] Starting Server Process 2 (MathExt + Counter)...\n", getpid());

    MathExtService math_ext;
    CounterService counter;

    auto& reg = ServiceRegistry::instance();
    if (reg.registerService("math_ext_service", &math_ext) < 0) {
        fprintf(stderr, "[Server2] Failed to register math_ext_service\n");
        return 1;
    }

    if (reg.registerService("counter_service", &counter) < 0) {
        fprintf(stderr, "[Server2] Failed to register counter_service\n");
        return 1;
    }

    // Start server looper with 4 worker threads
    IpcThread::startLooper(4);

    return 0;
}
