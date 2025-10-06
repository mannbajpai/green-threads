#include "green_thread.hpp"
#include <iostream>
#include <chrono>
#include <thread>

int main() {
    gt::init_scheduler();

    int shared = 0;
    gt::Mutex mtx;

    gt::spawn([&]{
        for (int i = 0; i < 5; ++i) {
            mtx.lock();
            shared++;
            std::cout << "Producer: " << shared << std::endl;
            mtx.unlock();
            gt::yield();
        }
    });

    gt::spawn([&]{
        for (int i = 0; i < 5; ++i) {
            mtx.lock();
            std::cout << "Consumer: " << shared << std::endl;
            mtx.unlock();
            gt::yield();
        }
    });

    std::cout << "Starting scheduler\n";
    gt::run_scheduler();
    std::cout << "All green threads finished\n";
    return 0;
}
