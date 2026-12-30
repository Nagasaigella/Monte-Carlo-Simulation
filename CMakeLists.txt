cmake_minimum_required(VERSION 3.20)
project(monte_carlo_cpp VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(mc_pi src/main.cpp)

if(MSVC)
    target_compile_options(mc_pi PRIVATE /W4 /O2)
else()
    target_compile_options(mc_pi PRIVATE -O3 -Wall -Wextra -Wpedantic)
endif()

find_package(Threads REQUIRED)
target_link_libraries(mc_pi PRIVATE Threads::Threads)
