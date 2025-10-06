cmake_minimum_required(VERSION 3.10)
project(greenthreads_ucontext LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add include directory
include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(greenthreads
    src/main.cpp
    src/green_scheduler.cpp
)

add_executable(pingpong
    examples/pingpong.cpp
    src/green_scheduler.cpp
)

add_executable(run_bench
    bench/run_bench.cpp
    src/green_scheduler.cpp
)

# On some systems ucontext functions are in libc; normally no extra libs needed.
# Keep optimization off for easier debugging; for real bench use -O2
target_compile_options(greenthreads PRIVATE -g)
target_compile_options(pingpong PRIVATE -g)
target_compile_options(run_bench PRIVATE -g)
