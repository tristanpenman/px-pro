cmake_minimum_required(VERSION 4.0)
project(px-pro VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(PROJECT_SOURCES
    src/bus.cpp
    src/cpu.cpp
    src/main.cpp
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
