
cmake_minimum_required(VERSION 3.16)

project(SystemScope)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(SystemScope
    src/main.cpp
    src/RAM.cpp
    src/CPU.cpp
    src/Process.cpp
    src/SystemInfo.cpp
    src/Storage.cpp
)

target_include_directories(SystemScope PRIVATE include)