cmake_minimum_required(VERSION 3.20)
project(high_performance_http_server LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to Debug if the user doesn't choose (use -DCMAKE_BUILD_TYPE=Release for benchmarks)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

option(ENABLE_SANITIZERS "Build with AddressSanitizer + UBSan" OFF)

find_package(Boost 1.74 REQUIRED)      # Asio + Beast are header-only
find_package(Threads REQUIRED)         # Asio uses pthreads internally

add_executable(http_server src/main.cpp)
target_link_libraries(http_server PRIVATE Boost::headers Threads::Threads)
target_compile_options(http_server PRIVATE -Wall -Wextra -Wpedantic)

if(ENABLE_SANITIZERS)
  target_compile_options(http_server PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(http_server PRIVATE -fsanitize=address,undefined)
endif()