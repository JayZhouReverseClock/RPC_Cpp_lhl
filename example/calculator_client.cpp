#include "ICalculator.h"
#include <cstdio>
#include <unistd.h>
#include <thread>
#include <vector>

void run_client_thread(int thread_id)
{
    printf("[Client-Thread-%d] Initializing proxy...\n", thread_id);
    ICalculatorFrontProxy calc;

    printf("[Client-Thread-%d] Calling add(10, 20)...\n", thread_id);
    int sum = calc.add(10, 20);
    printf("[Client-Thread-%d] Result of add(10, 20) = %d\n", thread_id, sum);

    printf("[Client-Thread-%d] Calling subtract(100, 42)...\n", thread_id);
    int diff = calc.subtract(100, 42);
    printf("[Client-Thread-%d] Result of subtract(100, 42) = %d\n", thread_id, diff);

    printf("[Client-Thread-%d] Calling multiply(7, 8)...\n", thread_id);
    int prod = calc.multiply(7, 8);
    printf("[Client-Thread-%d] Result of multiply(7, 8) = %d\n", thread_id, prod);
}

int main(void)
{
    printf("[Client] Starting concurrent test with 3 client threads...\n");
    std::vector<std::thread> threads;
    for (int i = 0; i < 3; i++) {
        threads.emplace_back(run_client_thread, i + 1);
    }

    for (auto& t : threads) {
        if (t.joinable())
            t.join();
    }

    printf("[Client] All threads finished successfully!\n");
    return 0;
}
