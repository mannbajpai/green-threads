#ifndef GREEN_SCHEDULER_HPP
#define GREEN_SCHEDULER_HPP

#include <functional>
#include <cstdint>

namespace gt {

using ThreadFunc = std::function<void()>;

// Initialize library (optional)
void init_scheduler();

// Spawn a new green thread that will run `fn`.
void spawn(ThreadFunc fn);

// Yield from current green thread back to scheduler (cooperative).
void yield();

// Run the scheduler loop until no ready threads remain.
void run_scheduler();

// Convenience: get number of ready threads (for tests)
std::size_t ready_count();

} // namespace gt

#endif // GREEN_SCHEDULER_HPP
