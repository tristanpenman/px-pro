# Emulator

This directory contains source code for a PX Pro emulator.

## Dependencies

This project depends on [Dear ImGui](https://github.com/ocornut/imgui) and [GLFW](https://www.glfw.org/). These should be automatically fetched by CMake, when you follow the instructions below.

## Build

Usual CMake boilerplate:

```
mkdir build
cd build
cmake ..
```

This should automatically fetch Dear ImGui and GLFW.

Now you can compile the project using `make`:

```
make -j 4
```

The resulting binary should be written to `build/px-pro`.

## Test Suite

The command above should also build the test suite to `build/test-suite`. This runs a range of smaller tests designed to verify behaviour of the emulated CPU.

## ROMs

The emulator needs a ROM before it can do anything interesting. These can be found in the [roms](../roms) directory.

A path to a ROM file can be provided as an argument to `px-pro`:

```bash
px-pro <rom-path>
```
