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
if(NOT EMSCRIPTEN)
    find_package(OpenGL REQUIRED)
endif()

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
    # Latest master: Jun 23, 2026
    # Addresses warnings while building with C++20 enabled
    GIT_TAG 8b53336
)
FetchContent_MakeAvailable(googletest)

# -----------------------------------------------------------------------------
# GLFW
# -----------------------------------------------------------------------------

set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW documentation" FORCE)

if(UNIX AND NOT APPLE)
    find_program(WAYLAND_SCANNER_EXECUTABLE wayland-scanner)
    if(NOT WAYLAND_SCANNER_EXECUTABLE)
        message(STATUS "wayland-scanner not found; disabling GLFW Wayland support")
        set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "Build GLFW Wayland support" FORCE)
    endif()
endif()

if(NOT EMSCRIPTEN)
    FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4
    )
    FetchContent_MakeAvailable(glfw)

    set(GLFW_DIR ${glfw_SOURCE_DIR}/include)
endif()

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

    # Backends: GLFW + OpenGL
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
)

if(EMSCRIPTEN)
    target_sources(imgui PRIVATE ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp)
    target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_ES2 GLFW_INCLUDE_ES2)
else()
    target_sources(imgui PRIVATE ${IMGUI_DIR}/backends/imgui_impl_opengl2.cpp)
endif()

target_include_directories(imgui PUBLIC
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

if(NOT EMSCRIPTEN)
    target_include_directories(imgui PUBLIC ${GLFW_DIR})
endif()

# -----------------------------------------------------------------------------
# Native File Dialog
# -----------------------------------------------------------------------------

set(NFD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(NFD_INSTALL OFF CACHE BOOL "" FORCE)

if(NOT EMSCRIPTEN)
    FetchContent_Declare(
        nfd
        GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
        GIT_TAG v1.3.0
    )
    FetchContent_MakeAvailable(nfd)
endif()

# -----------------------------------------------------------------------------
# PX Emulator
# -----------------------------------------------------------------------------

set(EMU_SRC_DIR ${PROJECT_SOURCE_DIR}/cpp/src)

add_executable(px-emu
    ${EMU_SRC_DIR}/bus.cc
    ${EMU_SRC_DIR}/cpu.cc
    ${EMU_SRC_DIR}/machine.cc
    ${EMU_SRC_DIR}/main.cc
    ${EMU_SRC_DIR}/ppu.cc
    ${EMU_SRC_DIR}/window.cc
)

target_include_directories(px-emu PRIVATE
    ${EMU_SRC_DIR}
)

target_compile_definitions(px-emu PRIVATE
    "GL_SILENCE_DEPRECATION"
)

target_link_libraries(px-emu PRIVATE imgui)

if(EMSCRIPTEN)
    target_compile_definitions(px-emu PRIVATE PX_EMSCRIPTEN GLFW_INCLUDE_ES2)
    target_link_options(px-emu PRIVATE
        "-sUSE_GLFW=3"
        "-sFULL_ES2=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sSTACK_SIZE=1048576"
        "-sEXPORTED_RUNTIME_METHODS=FS"
    )
    configure_file(web/index.html index.html COPYONLY)
else()
    target_link_libraries(px-emu PRIVATE glfw nfd OpenGL::GL)
endif()

add_subdirectory(roms)

# -----------------------------------------------------------------------------
# PX Emulator - Test Suite
# -----------------------------------------------------------------------------

enable_testing()

set(EMU_TEST_DIR ${PROJECT_SOURCE_DIR}/cpp/tests)

add_executable(px-tests
    ${EMU_SRC_DIR}/bus.cc
    ${EMU_SRC_DIR}/cpu.cc
    ${EMU_SRC_DIR}/machine.cc
    ${EMU_SRC_DIR}/ppu.cc
    ${EMU_TEST_DIR}/cpu_test.cc
    ${EMU_TEST_DIR}/machine_test.cc
    ${EMU_TEST_DIR}/ppu_test.cc
)

target_include_directories(px-tests PRIVATE
    ${EMU_SRC_DIR}
)

target_link_libraries(px-tests PRIVATE
    GTest::gtest_main
)

if(TARGET px-rom-bios)
    add_dependencies(px-tests px-rom-bios)
    target_sources(px-tests PRIVATE ${EMU_TEST_DIR}/bios_test.cc)
    target_compile_definitions(px-tests PRIVATE PX_TEST_BIOS_DIR="${PROJECT_BINARY_DIR}/roms/bios")
endif()

add_test(NAME cpu_test COMMAND px-tests)

# -----------------------------------------------------------------------------
# PX Debug
# -----------------------------------------------------------------------------

add_executable(px-debug
    ${EMU_SRC_DIR}/debug.cc
    ${EMU_SRC_DIR}/hw/protocol.cc
    ${EMU_SRC_DIR}/hw/serial.cc
)

target_include_directories(px-debug PRIVATE
    ${EMU_SRC_DIR}
)
