# WSL Setup

These notes cover the Linux GUI dependencies needed by the emulator, when developing with Ubuntu on WSL / WSLg.

## Packages

Install the build tools, OpenGL/X11 headers, and GTK file chooser dependencies:

```bash
sudo apt update
sudo apt install build-essential pkg-config libgl1-mesa-dev libglx-dev libopengl-dev xorg-dev libgtk-3-dev
```

The default Linux file picker uses GTK through Native File Dialog Extended. This avoids requiring a working `xdg-desktop-portal` session inside WSL.

## Configure

After installing dependencies, configure from a clean build directory:

```bash
rm -rf build
cmake -S . -B build
cmake --build build --target px-pro test-suite
```

If `wayland-scanner` is not installed, CMake disables GLFW's Wayland backend and builds the X11 backend instead. That is expected and works with WSLg.
