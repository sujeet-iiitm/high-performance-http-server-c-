cmake_minimum_required(VERSION 3.20)
project(high_performance_http_server LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

option(ENABLE_SANITIZERS "Build with AddressSanitizer + UBSan" OFF)

find_package(Boost 1.74 REQUIRED)
find_package(Threads REQUIRED)

add_executable(http_server
  src/main.cpp
  src/server/router.cpp
  src/server/session.cpp
)

target_include_directories(http_server PRIVATE include)
target_link_libraries(http_server PRIVATE Boost::headers Threads::Threads)
target_compile_options(http_server PRIVATE -Wall -Wextra -Wpedantic)

option(ENABLE_TSAN "Build with ThreadSanitizer" OFF)

if(ENABLE_SANITIZERS)
  target_compile_options(http_server PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(http_server PRIVATE -fsanitize=address,undefined)
endif()

if(ENABLE_TSAN)
  target_compile_options(http_server PRIVATE -fsanitize=thread -fno-omit-frame-pointer -g)
  target_link_options(http_server PRIVATE -fsanitize=thread)
endif()