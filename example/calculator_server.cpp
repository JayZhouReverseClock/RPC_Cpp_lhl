#include "ICalculator.h"
#include "rpc/ServiceRegistry.h"
#include "rpc/IpcThread.h"
#include <cstdio>
#include <unistd.h>

class CalculatorService : public ICalculatorBackProxy {
public:
    int add(int a, int b) override {
        printf("[Server CalculatorService] add(%d, %d)\n", a, b);
        return a + b;
    }
    
    int subtract(int a, int b) override {
        printf("[Server CalculatorService] subtract(%d, %d)\n", a, b);
        return a - b;
    }
    
    int multiply(int a, int b) override {
        printf("[Server CalculatorService] multiply(%d, %d)\n", a, b);
        return a * b;
    }
};

int main(void)
{
    printf("[Server] Initializing service...\n");
    CalculatorService svc;
    
    int handle = ServiceRegistry::instance().registerService("calculator_service", &svc);
    if (handle < 0) {
        fprintf(stderr, "[Server] Failed to register service!\n");
        return 1;
    }
    printf("[Server] Registered 'calculator_service' with handle=%d\n", handle);

    printf("[Server] Starting event loop (2 worker threads)...\n");
    IpcThread::startLooper(2);

    return 0;
}
