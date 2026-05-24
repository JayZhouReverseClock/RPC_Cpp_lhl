#include "ICalculator.h"
#include "IGreeter.h"
#include "IMathExt.h"
#include "ICounter.h"

#include <thread>
#include <vector>
#include <cstdio>
#include <unistd.h>
#include <sys/syscall.h>

void run_calculator() {
    long tid = syscall(SYS_gettid);
    ICalculatorFrontProxy client;
    printf("[Client tid=%ld] Calculator proxy initialized\n", tid);
    for (int i = 1; i <= 5; ++i) {
        int r_add = client.add(10 * i, 5 * i);
        int r_sub = client.subtract(10 * i, 5 * i);
        int r_mul = client.multiply(10 * i, 5 * i);
        printf("[Client tid=%ld] Calc results: add=%d, sub=%d, mul=%d\n", tid, r_add, r_sub, r_mul);
        usleep(50000); // 50ms
    }
}

void run_greeter() {
    long tid = syscall(SYS_gettid);
    IGreeterFrontProxy client;
    printf("[Client tid=%ld] Greeter proxy initialized\n", tid);
    for (int i = 1; i <= 5; ++i) {
        int r_greet = client.greet(i);
        printf("[Client tid=%ld] Greeter result: greet(%d) -> %d\n", tid, i, r_greet);
        usleep(60000); // 60ms
    }
}

void run_mathext() {
    long tid = syscall(SYS_gettid);
    IMathExtFrontProxy client;
    printf("[Client tid=%ld] MathExt proxy initialized\n", tid);
    for (int i = 1; i <= 5; ++i) {
        int r_pow = client.power(2, i);
        int r_mod = client.modulo(10 * i, 3);
        printf("[Client tid=%ld] MathExt results: power(2, %d)=%d, modulo=%d\n", tid, i, r_pow, r_mod);
        usleep(70000); // 70ms
    }
}

void run_counter() {
    long tid = syscall(SYS_gettid);
    ICounterFrontProxy client;
    printf("[Client tid=%ld] Counter proxy initialized\n", tid);
    for (int i = 1; i <= 5; ++i) {
        int r_inc = client.increment(i);
        int r_val = client.get_value();
        printf("[Client tid=%ld] Counter results: increment(%d)->%d, get_value->%d\n", tid, i, r_inc, r_val);
        usleep(80000); // 80ms
    }
}

int main() {
    printf("[Client pid=%d] Starting Client Process...\n", getpid());
    
    std::thread t1(run_calculator);
    std::thread t2(run_greeter);
    std::thread t3(run_mathext);
    std::thread t4(run_counter);
    
    t1.join();
    t2.join();
    t3.join();
    t4.join();
    
    printf("[Client pid=%d] Client Process Finished.\n", getpid());
    return 0;
}
