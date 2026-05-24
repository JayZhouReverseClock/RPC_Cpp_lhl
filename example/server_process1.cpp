#include "rpc/IpcThread.h"
#include "rpc/ServiceRegistry.h"
#include "ICalculator.h"
#include "IGreeter.h"

#include <cstdio>
#include <unistd.h>
#include <sys/syscall.h>

class CalculatorService : public ICalculatorBackProxy {
public:
    int add(int a, int b) override {
        long tid = syscall(SYS_gettid);
        printf("[Server1 pid=%d tid=%ld] Calculator::add(%d, %d)\n", getpid(), tid, a, b);
        return a + b;
    }

    int subtract(int a, int b) override {
        long tid = syscall(SYS_gettid);
        printf("[Server1 pid=%d tid=%ld] Calculator::subtract(%d, %d)\n", getpid(), tid, a, b);
        return a - b;
    }

    int multiply(int a, int b) override {
        long tid = syscall(SYS_gettid);
        printf("[Server1 pid=%d tid=%ld] Calculator::multiply(%d, %d)\n", getpid(), tid, a, b);
        return a * b;
    }
};

class GreeterService : public IGreeterBackProxy {
public:
    int greet(int id) override {
        long tid = syscall(SYS_gettid);
        printf("[Server1 pid=%d tid=%ld] Greeter::greet(id=%d)\n", getpid(), tid, id);
        return id * 100;
    }
};

int main() {
    printf("[Server1 pid=%d] Starting Server Process 1 (Calculator + Greeter)...\n", getpid());

    CalculatorService calc;
    GreeterService greet;

    auto& reg = ServiceRegistry::instance();
    if (reg.registerService("calculator_service", &calc) < 0) {
        fprintf(stderr, "[Server1] Failed to register calculator_service\n");
        return 1;
    }

    if (reg.registerService("greeter_service", &greet) < 0) {
        fprintf(stderr, "[Server1] Failed to register greeter_service\n");
        return 1;
    }

    // Start server looper with 4 worker threads
    IpcThread::startLooper(4);

    return 0;
}
