#include "green_thread.hpp"
#include <iostream>
#include <chrono>
#include <ctime>

static inline uint64_t now_ns() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return uint64_t(ts.tv_sec) * 1'000'000'000 + ts.tv_nsec;
}

int main() {
    gt::init_scheduler();

    const int N = 100000;
    uint64_t start = now_ns();

    gt::spawn([N]{
        for (int i = 0; i < N; ++i) {
            gt::yield();
        }
    });

    gt::spawn([N]{
        for (int i = 0; i < N; ++i) {
            gt::yield();
        }
    });

    gt::run_scheduler();

    uint64_t end = now_ns();
    uint64_t total_ns = end - start;
    double latency_ns = double(total_ns) / (2 * N);
    std::cout << "Context switch latency: " << latency_ns << " ns" << std::endl;

    return 0;
}
