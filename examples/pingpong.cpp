#include "green_thread.hpp"
#include <iostream>

int main() {
    gt::init_scheduler();

    gt::spawn([]{
        for (int i = 0; i < 10; ++i) {
            std::cout << "ping" << std::endl;
            gt::yield();
        }
    });

    gt::spawn([]{
        for (int i = 0; i < 10; ++i) {
            std::cout << "pong" << std::endl;
            gt::yield();
        }
    });

    gt::run_scheduler();
    return 0;
}
