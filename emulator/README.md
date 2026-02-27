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
