#pragma once

#include <functional>
#include <memory>
#include <deque>
#include <atomic>

namespace gt {

struct GT; // forward declare

using ThreadFunc = std::function<void()>;

// Global functions for simple API
void init_scheduler();
void spawn(std::function<void()> fn);
void yield();
void run_scheduler();
void start_preemption(int ms = 10);
void stop_preemption();

class Thread {
public:
    Thread(ThreadFunc fn, void* arg = nullptr);
    ~Thread();
    void join();
    void detach();
    // TODO: id/state introspection
};

class Scheduler {
public:
    enum class Policy { RoundRobin, Priority };
    Scheduler(Policy p = Policy::RoundRobin);
    void run();          // start scheduling loop (runs until no ready threads)
    void stop();
    // TODO: configuration: time slice for preemption, etc.
};

// User-level sync primitives:
class Mutex {
public:
    Mutex();
    ~Mutex();
    void lock();
    void unlock();
private:
    bool locked = false;
    std::deque<GT*> wait_queue;
};

class CondVar {
public:
    CondVar();
    ~CondVar();
    void wait(Mutex& m);
    void notify_one();
    void notify_all();
private:
    std::deque<GT*> wait_queue;
};

} // namespace gt
