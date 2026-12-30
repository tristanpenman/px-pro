# PX Pro

The _PX Pro_ is an 8-bit inspired game console, based on the [Papilio Pro](https://www.seeedstudio.com/Papilio-Pro-p-1301.html?srsltid=AfmBOopjvMliKlYghsTus5hxIv_SAKLbXbddXVaZuE8zFv_kOV5bLckM) FPGA development board. This project has no affiliation with [Seeed Studio](https://www.seeedstudio.com), the original creators of the development board.

## Project Goals

The aim of this project is to implement a simple computer architecture, capable of operating as a game console, or running a simple operating system. The system should be modelled on an existing CPU architecture, such as the 6502, to ensure availability of easily-adapted source code.

Graphics should be based on a sprite engine, similar to the [NES PPU](https://www.nesdev.org/wiki/PPU). The PX's main departure from classic 8-bit consoles is improved colour support - 4096 in total - but it is still palette-based. It also aims to produce 320x240 output, upscaled to 640x480 VGA.

## Emulator

The project includes an emulator that can be run as a desktop application. It can be built for the web using [Emscripten](https://emscripten.org/). The emulator is written in C++ and uses [Dear ImGui](https://github.com/ocornut/imgui) for layout and UI components:

![Emulator](images/emulator.png)

## FPGA

The Papilio Pro features a [Xilinx Spartan 6 LX FPGA](https://docs.amd.com/v/u/en-US/ds160), which is quite capable of simple bitmap and sprite-based graphics, audio output, and handling input from multiple controllers.

The development board allows expansion via 48 I/O pins:

![Papilio Pro](images/papilio-pro.jpg)

Key capabilities:

- Dual Channel FTDI FT2232 USB 2.0 Full Speed Interface
- 8MB SDRAM (Requires an SDRAM controller IP block)
- 8MB SPI Flash (Stores FPGA bitstream and other data)

For the **Spartan-6 LX9 (XC6SLX9)** specifically:

- **Logic cells**: 9,152
- **Slices**: 1,430 slices total
- **LUTs / FFs**: 5,720 LUTs and 11,440 flip-flops (4 LUT + 8 FF per slice)
- **Block RAM**: 32 × 18 Kb BRAM = 576 Kb total (each 18 Kb can be split into 2 × 9 Kb)

## I/O

The current prototype makes use of the Papilio Arcade MegaWing, which provides a range of I/O ports:

![Arcade MegaWing](images/arcade-megawing.jpg)

The MegaWing connects directly to the Papilio Pro via GPIO pins, and provides two SEGA-style controller ports, two PS/2 ports and a 3.5 audio jack.

The MegaWing also supports 12-bit VGA (4096 colours), and the Spartan 6 LX is quite capable of generating a 640x480 video signal. In practice, the output of would be upscaled from 320x240.

## Emulator

The [cpp](cpp) directory contains source code for a PX Pro emulator.

### Dependencies

The emulator depends on [Dear ImGui](https://github.com/ocornut/imgui), [GLFW](https://www.glfw.org/), [GoogleTest](https://github.com/google/googletest), and [Native File Dialog Extended](https://github.com/btzy/nativefiledialog-extended). These should be automatically fetched by CMake, when you follow the instructions below.

Some platform libraries still need to be installed through your system package manager.

On Ubuntu/Debian, install the required build tools, OpenGL, X11, and GTK dependencies with:

```bash
sudo apt update
sudo apt install build-essential pkg-config libgl1-mesa-dev libglx-dev libopengl-dev xorg-dev libgtk-3-dev
```

### Wayland

To enable Wayland support on Ubuntu/Debian, install:

```bash
sudo apt install wayland-protocols libwayland-dev libxkbcommon-dev
```

If CMake has already cached a failed dependency check, remove the build directory and configure again.

### WSL

For WSL-specific GUI setup notes, see [WSL.md](WSL.md).

### CMake

This project uses an out-of-source CMake build.

```
mkdir build
cd build
cmake ..
```

This should automatically fetch Dear ImGui, GLFW, and any other dependencies.

Now you can compile the project using `make`:

```
make -j 4
```

The resulting binary should be written to `build/px-pro`.

## Test Suite

The emulator includes a test suite, which is built as `build/px-tests`.

The test suite includes a range of unit tests designed to verify behaviour of the emulated CPU.

## ROMs

Both the emulator and FPGA need a ROM in order to do anything interesting. These can be found in the [roms](roms) directory.

A path to a ROM file can be provided as an argument to the `px-pro` emulator:

```bash
px-pro --bios <rom-path>
```

For the FPGA, ROMs must be currently be baked in via a .coe file.

## Planning

I have been writing up my initial notes and research in the [notes](notes) directory. This includes:

* [CPU](notes/cpu.md)
* [Emulation](notes/emulation.md)
* [PPU](notes/ppu.md)
* [Storage](notes/storage.md)

A higher level project plan can be found [here](PLAN.md).

## Project Structure

The current project structure is:

```
px-pro/
├─ cpp/                           # Emulator source bundle
│  ├─ src/                        # Main emulator source
│  └─ tests/                      # Test suite
├─ debug/                         # Hardware debugger bundle
│  └─ src/                        # Debugger source
├─ notes/                         # Initial ideas and research
│  ├─ cpu.md
│  ├─ emulation.md
│  └─ ...
├─ roms/
│  ├─ bios/
│  │  ├─ bios.s
│  │  ├─ bios.cfg
│  │  ├─ bios.bin
│  │  └─ Makefile                 # Build BIOS ROM for milestone 1
│  ├─ samples/
│  │  ├─ checkerboard/            # minimal FB example
│  │  |  ├─ checkerboard.cfg
│  │  |  ├─ checkerboard.s
│  │  |  └─ Makefile
│  │  └─ hello/                   # minimal PRG/CHR sample
│  │     ├─ hello.cfg
│  │     ├─ hello.s
│  │     └─ Makefile
│  └─ coe.py                      # script for converting .bin files to .coe
├─ rtl/                           # VHDL sources for Xilinx ISE
│  ├─ bus/
│  │  ├─ bus_arbiter.vhd
│  │  ├─ bus_decode.vhd
│  │  └─ bus_mmu.vhd
│  ├─ cpu/
│  │  ├─ T65/
│  │  │  ├─ T65.vhd               # T65 6502 core
│  │  │  └─ ...
│  │  ├─ cpu_core.vhd             # Main CPU core (wrapper for T65)
│  │  ├─ cpu_core_tb.vhd          # Main CPU testbench
│  ├─ mem/
│  │  ├─ bios_rom.vhd             # Block RAM initialised with BIOS code
│  │  ├─ wram.vhd
│  │  ├─ vram.vhd
│  │  └─ sram.vhd
│  ├─ ppu/
│  │  ├─ ppu_core.vhd             # PPU core
│  │  ├─ ppu_core_tb.vhd          # PPU core testbench
│  │  ├─ ppu_bg_pipeline.vhd
│  │  └─ ppu_sprite_pipeline.vhd
│  ├─ project/                    # ISE project files
│  │  ├─ ipcore_dir               # Xilinx IP cores
│  │  │  ├─ clock_divider.vhd     # Clock divider IP core
│  │  │  └─ ...
│  │  ├─ px_pro.xise
│  └─ top/                        # Board-specific configuration
│     ├─ papilio_pro/
│     │  └─ constraints.ucf       # Papilio Pro constraints
│     └─ px_pro.vhd               # Top-level RTL
│
├─ CMakeLists.txt                 # Top-level CMake file for emulator
├─ PLAN.md
└─ README.md
```

This might change. I'm dumping this here to keep me sane while the project initially takes shape.

## License

Project-owned source code and documentation are distributed under the MIT License in [LICENSE](LICENSE).

Third-party files retain their own licenses and notices. In particular, the T65 CPU core in `rtl/cpu/T65` has its own BSD-style license, and generated Xilinx IP files in `rtl/project/ipcore_dir` are subject to the Xilinx terms included in those files. The MIT License does not replace or relicense those materials.
