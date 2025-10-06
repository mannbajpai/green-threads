# Green Threads Library

A user-space threading library implemented in C++17 on Linux, providing cooperative and preemptive green threads with synchronization primitives.

## Features

- Cooperative scheduling using `ucontext`
- Preemptive scheduling with signals and timers
- User-level Mutex and Condition Variables
- Low overhead context switching (~1.4 μs)
- Simple API for spawning and yielding threads

## Build

```bash
mkdir build && cd build
cmake ..
make
```

## Run Examples

```bash
./greenthreads  # Basic demo
./pingpong      # Ping-pong example
./run_bench     # Context switch benchmark
```

## API

```cpp
namespace gt {
  void init_scheduler();
  void spawn(std::function<void()> fn);
  void yield();
  void run_scheduler();
  void start_preemption(int ms); // Start preemptive scheduling
  void stop_preemption();

  class Mutex {
    void lock();
    void unlock();
  };

  class CondVar {
    void wait(Mutex& m);
    void notify_one();
    void notify_all();
  };
}
```

## Architecture

- Threads are created with `ucontext` for separate stacks
- Scheduler uses a round-robin ready queue
- Preemption uses `SIGVTALRM` and `setitimer` to interrupt running threads
- Synchronization is scheduler-aware, blocking threads yield control

## Benchmarks

Context switch latency: ~1.4 μs (measured with 100k switches)

## Limitations

- Blocking syscalls block all green threads (use non-blocking I/O)
- No M:N threading (single kernel thread)
- Preemption may have signal safety issues in complex code
