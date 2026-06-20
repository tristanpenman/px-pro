cmake_minimum_required(VERSION 3.28)
project(px-pro VERSION 1.0 LANGUAGES CXX)

set(COPYRIGHT "Copyright (c) 2026 Tristan Penman")
set(IDENTIFIER "com.tristanpenman.px-pro")

# Force out-of-source builds
set(CMAKE_DISABLE_SOURCE_CHANGES ON)
set(CMAKE_DISABLE_IN_SOURCE_BUILD ON)

# C++20 is required
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# System dependencies
find_package(OpenGL REQUIRED)

# Easier than Git submodules
include(FetchContent)

# Default to Debug for single-config generators if user didn't specify anything
get_property(isMultiConfig GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT isMultiConfig AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# -----------------------------------------------------------------------------
# GoogleTest
# -----------------------------------------------------------------------------

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
)
FetchContent_MakeAvailable(googletest)

# -----------------------------------------------------------------------------
# GLFW
# -----------------------------------------------------------------------------

if(UNIX AND NOT APPLE)
    find_program(WAYLAND_SCANNER_EXECUTABLE wayland-scanner)
    if(NOT WAYLAND_SCANNER_EXECUTABLE)
        message(STATUS "wayland-scanner not found; disabling GLFW Wayland support")
        set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "Build GLFW Wayland support" FORCE)
    endif()
endif()

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)
FetchContent_MakeAvailable(glfw)

set(GLFW_DIR ${glfw_SOURCE_DIR}/include)

# -----------------------------------------------------------------------------
# Dear ImGui
# -----------------------------------------------------------------------------

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.6-docking
)
FetchContent_MakeAvailable(imgui)

set(IMGUI_DIR ${imgui_SOURCE_DIR})

add_library(imgui
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp

    # Backends: GLFW + OpenGL2
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp
)

target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
    ${GLFW_DIR}
)

# -----------------------------------------------------------------------------
# Native File Dialog
# -----------------------------------------------------------------------------

set(NFD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(NFD_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    nfd
    GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
    GIT_TAG v1.3.0
)
FetchContent_MakeAvailable(nfd)

# -----------------------------------------------------------------------------
# PX Emulator
# -----------------------------------------------------------------------------

set(EMU_SRC_DIR ${PROJECT_SOURCE_DIR}/cpp/src)

add_executable(px-emu
    ${EMU_SRC_DIR}/bus.cpp
    ${EMU_SRC_DIR}/cpu.cpp
    ${EMU_SRC_DIR}/main.cpp
    ${EMU_SRC_DIR}/ppu.cpp
    ${EMU_SRC_DIR}/window.cpp
)

target_include_directories(px-emu PRIVATE
    ${EMU_SRC_DIR}
)

target_compile_definitions(px-emu PRIVATE
    "GL_SILENCE_DEPRECATION"
)

target_link_libraries(px-emu PRIVATE
    imgui
    glfw
    nfd
    OpenGL::GL
)

# -----------------------------------------------------------------------------
# PX Emulator - Test Suite
# -----------------------------------------------------------------------------

enable_testing()

set(EMU_TEST_DIR ${PROJECT_SOURCE_DIR}/cpp/test)

add_executable(px-emu-test
    ${EMU_SRC_DIR}/bus.cpp
    ${EMU_SRC_DIR}/cpu.cpp
    ${EMU_SRC_DIR}/ppu.cpp
    ${EMU_TEST_DIR}/cpu_test.cpp
    ${EMU_TEST_DIR}/ppu_test.cpp
)

target_include_directories(px-emu-test PRIVATE
    ${EMU_SRC_DIR}
)

target_link_libraries(px-emu-test PRIVATE
    GTest::gtest_main
)

add_test(NAME cpu_test COMMAND px-emu-test)

# -----------------------------------------------------------------------------
# PX Debug
# -----------------------------------------------------------------------------

set(DEBUG_SRC_DIR ${PROJECT_SOURCE_DIR}/debug/src)

add_executable(px-debug
    ${DEBUG_SRC_DIR}/debug_protocol.cpp
    ${DEBUG_SRC_DIR}/main.cpp
    ${DEBUG_SRC_DIR}/serial_port.cpp
)

target_include_directories(px-debug PRIVATE
    ${DEBUG_DIR}
)
