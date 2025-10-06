# Design Document

## Overview

This library implements user-space green threads on Linux using `ucontext` for context switching. It supports both cooperative and preemptive scheduling, with user-level synchronization primitives.

## Architecture

### Thread Representation

Each green thread (`GT`) has:
- `ucontext_t ctx`: Context for stack and registers
- `std::unique_ptr<char[]> stack`: 64KB stack
- `std::function<void()> fn`: Thread function
- `bool finished`: Completion flag

### Scheduler

- `std::deque<GT*> ready_queue`: Ready threads
- `std::vector<std::unique_ptr<GT>> all_threads`: Thread storage
- `GT* current_thread`: Currently running thread

### Scheduling

- **Cooperative**: Threads yield explicitly via `swapcontext`
- **Preemptive**: `SIGVTALRM` handler interrupts and reschedules

### Synchronization

- **Mutex**: Spin-lock with wait queue, yields on contention
- **CondVar**: Wait queue, notified threads moved to ready

## Tradeoffs

- **Pros**: Low overhead, fine-grained concurrency
- **Cons**: Blocking syscalls halt all threads, signal safety for preemption
- **Alternatives**: Assembly context switch for better performance

## Future Improvements

- Assembly-based context switching
- I/O integration with epoll
- M:N threading
- Priority scheduling
