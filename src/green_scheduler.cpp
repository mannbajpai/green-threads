#include "green_thread.hpp"

#include <ucontext.h>
#include <vector>
#include <memory>
#include <deque>
#include <iostream>
#include <cstdlib>
#include <cassert>
#include <signal.h>
#include <sys/time.h>

namespace gt {

constexpr std::size_t STACK_SIZE = 64 * 1024; // 64KB per green thread

struct GT {
    ucontext_t ctx;
    std::unique_ptr<char[]> stack;
    std::function<void()> fn;
    bool finished = false;
};

static ucontext_t scheduler_ctx;
static std::deque<GT*> ready_queue;
static std::vector<std::unique_ptr<GT>> all_threads;
static GT* current = nullptr; // pointer to currently running green thread

// trampoline called when a green thread starts.
// We need C linkage / plain function pointer for makecontext.
extern "C" void thread_trampoline(uintptr_t p) {
    GT* t = reinterpret_cast<GT*>(p);
    // Run user's function
    t->fn();
    // Mark finished and return to scheduler. uc_link was set to &scheduler_ctx (so returning will go there)
    t->finished = true;
    // ensure we return to scheduler context (uc_link will handle it)
    // But to be explicit:
    setcontext(&scheduler_ctx);
}

// Create and enqueue a new green thread
void spawn(std::function<void()> fn) {
    auto t = std::make_unique<GT>();
    t->stack.reset(new char[STACK_SIZE]);
    t->fn = std::move(fn);
    // prepare context
    if (getcontext(&t->ctx) == -1) {
        perror("getcontext");
        std::exit(1);
    }
    t->ctx.uc_stack.ss_sp = t->stack.get();
    t->ctx.uc_stack.ss_size = STACK_SIZE;
    t->ctx.uc_link = &scheduler_ctx; // when thread returns, go to scheduler
    // makecontext takes a function pointer with signature void(*)() but glibc supports passing integer args.
    makecontext(&t->ctx, (void(*)())thread_trampoline, 1, (uintptr_t)t.get());
    all_threads.push_back(std::move(t));
    ready_queue.push_back(all_threads.back().get());
}

void yield() {
    if (!current) return; // nothing to yield from (e.g., called outside green thread)
    // swap context from current thread to scheduler
    if (swapcontext(&current->ctx, &scheduler_ctx) == -1) {
        perror("swapcontext in yield");
        std::exit(1);
    }
}

void run_scheduler() {
    // scheduler loop
    while (!ready_queue.empty()) {
        // pop front (round-robin)
        GT* t = ready_queue.front();
        ready_queue.pop_front();

        // if it's already finished (shouldn't normally happen here) skip it
        if (t->finished) {
            continue;
        }

        // set current pointer to the raw pointer (we don't destroy the object while it's running)
        current = t;

        // swap to thread context (scheduler -> thread)
        if (swapcontext(&scheduler_ctx, &t->ctx) == -1) {
            perror("swapcontext scheduler->thread");
            std::exit(1);
        }

        // Execution resumes here when the thread yields or returns to uc_link.
        if (!t->finished) {
            // put back to ready queue for further scheduling
            ready_queue.push_back(t);
        } else {
            // thread completed; unique_ptr will go out of scope and free resources
            // current resets
            current = nullptr;
        }
    }

    // no more ready threads
    current = nullptr;
}

static bool scheduler_initialized = false;
static ucontext_t sched_ctx;
static GT* current_thread = nullptr;
static std::deque<GT*> wait_queue;

// signal handler for preemption
void preempt_handler(int, siginfo_t*, void*) {
    if (current_thread) {
        swapcontext(&current_thread->ctx, &sched_ctx);
    }
}

void init_scheduler() {
    if (!scheduler_initialized) {
        getcontext(&sched_ctx);
        // set up signal stack for handler
        static stack_t ss;
        ss.ss_sp = malloc(SIGSTKSZ);
        ss.ss_size = SIGSTKSZ;
        ss.ss_flags = 0;
        sigaltstack(&ss, nullptr);
        // set up signal handler for preemption
        struct sigaction sa = {};
        sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
        sa.sa_sigaction = preempt_handler;
        sigaction(SIGVTALRM, &sa, nullptr);
        scheduler_initialized = true;
    }
}

void start_preemption(int ms) {
    struct itimerval it = {};
    it.it_interval.tv_usec = ms * 1000;
    it.it_value = it.it_interval;
    setitimer(ITIMER_VIRTUAL, &it, nullptr);
}

void stop_preemption() {
    struct itimerval it = {};
    setitimer(ITIMER_VIRTUAL, &it, nullptr);
}

std::size_t ready_count() {
    return ready_queue.size();
}

// Implementations for classes

Thread::Thread(ThreadFunc fn, void* arg) {
    // For now, just spawn
    spawn(std::move(fn));
}

Thread::~Thread() {
    // TODO
}

void Thread::join() {
    // TODO: implement join
}

void Thread::detach() {
    // TODO
}

Scheduler::Scheduler(Policy p) {
    // TODO
}

void Scheduler::run() {
    run_scheduler();
}

void Scheduler::stop() {
    // TODO
}

Mutex::Mutex() : locked(false) {}

Mutex::~Mutex() {}

void Mutex::lock() {
    while (locked) {
        wait_queue.push_back(current);
        yield();
    }
    locked = true;
}

void Mutex::unlock() {
    locked = false;
    if (!wait_queue.empty()) {
        GT* waiter = wait_queue.front();
        wait_queue.pop_front();
        ready_queue.push_back(waiter);
    }
}

CondVar::CondVar() {}

CondVar::~CondVar() {}

void CondVar::wait(Mutex& m) {
    // unlock mutex, wait, then lock again
    m.unlock();
    wait_queue.push_back(current);
    yield();
    m.lock();
}

void CondVar::notify_one() {
    if (!wait_queue.empty()) {
        GT* waiter = wait_queue.front();
        wait_queue.pop_front();
        ready_queue.push_back(waiter);
    }
}

void CondVar::notify_all() {
    while (!wait_queue.empty()) {
        GT* waiter = wait_queue.front();
        wait_queue.pop_front();
        ready_queue.push_back(waiter);
    }
}

} // namespace gt
