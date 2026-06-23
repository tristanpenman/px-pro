# CPP

This directory contains the C++ tools for PX Pro. This includes the desktop emulator and the command line hardware debugger. Both are built from the top-level CMake project.

## Build

Configure the project from the repository root:

```bash
cmake -S . -B build
```

Build the emulator:

```bash
cmake --build build --target px-emu
```

Build the hardware debugger:

```bash
cmake --build build --target px-debug
```

Build the C++ test target:

```bash
cmake --build build --target px-tests
```

The executables are written to the configured CMake build directory. With the default build directory, they are available as `./build/px-emu` and `./build/px-debug`.

## Emulator

`px-emu` is the desktop emulator for the PX Pro console. It emulates the main system components in `cpp/src`, including the CPU, bus, and PPU, and uses Dear ImGui with GLFW and OpenGL for the UI.

Run it from the repository root:

```bash
./build/px-emu
```

To load a BIOS or binary image at startup, pass it with `--bios`:

```bash
./build/px-emu --bios roms/bios/bios.bin
```

The emulator dependencies are fetched by CMake where possible. Platform OpenGL, windowing, and file dialog dependencies still need to be installed through the system package manager.

## Debugger

`px-debug` is a command line debugger for the PX Pro hardware. It talks to the FPGA over the UART debug interface and provides a small REPL for halting, running, stepping, reading memory, writing memory, and loading binary files.

Connect the Papilio Pro USB cable and find the serial device exposed by the USB-UART adapter. On Linux, compare the output before and after connecting the board:

```bash
ls /dev/ttyUSB*
```

The debug interface defaults to `9600` baud, 8 data bits, no parity, and one stop bit. Hardware and software flow control should be disabled.

Start the debugger with the serial device:

```bash
./build/px-debug --port /dev/ttyUSB1
```

On Windows, pass the COM port instead:

```powershell
px-debug.exe --port COM4
```

If the serial device requires elevated access, either run the command with the appropriate permissions or add your user to the group that owns the device.

### Debugger Options

```text
px-debug --port <serial-device> [--baud 9600] [--rom file] [--load-address 8000] [--run]
```

Options:

* `--port`, `-p`: serial device or COM port to open.
* `--baud`, `-b`: serial baud rate. Defaults to `9600`.
* `--rom`: binary file to load after connecting.
* `--load-address`: hexadecimal load address for `--rom`. Defaults to `8000`.
* `--run`: run the CPU after loading `--rom`.
* `--help`, `-h`: print usage.

Example:

```bash
./build/px-debug --port /dev/ttyUSB1 --rom game.bin --load-address 8000 --run
```

### Debugger REPL

After connecting, `px-debug` prints the available commands and shows a `px-debug>` prompt.

```text
help                       Show command help
halt | h                   Halt the CPU
run | resume | r           Run the CPU
step | s                   Single-step the CPU
status | p                 Read CPU status register
pc | c                     Read program counter
read | m <addr> [count]    Read memory, count defaults to 1
write | w <addr> <byte>    Write memory byte
load <path> [addr]         Load a binary file, default addr is 8000
loadrun <path> [addr]      Load a binary file, then run
quit | exit                Leave the debugger
```

Addresses, counts, and byte values are hexadecimal. A `0x` prefix is accepted, but not required.

Examples:

```text
px-debug> halt
px-debug> pc
px-debug> status
px-debug> read 8000 20
px-debug> write 0200 FF
px-debug> step
px-debug> run
```

The `load` and `loadrun` commands write a binary file byte by byte through the hardware debug write command. They default to address `$8000`, and the target memory region must be writable in the RTL for the load to take effect.

## Tests

The emulator test suite is built through the `px-tests` target. It covers non-GUI emulator behavior such as CPU and PPU logic.

```bash
cmake --build build --target px-tests
ctest --test-dir build
```

## Troubleshooting

If emulator startup fails, verify that the system OpenGL and windowing dependencies are installed and that the project was configured successfully with CMake.

### Debugger Issues

If debugger connection fails, check that the device path or COM port is correct and that no other terminal program is using it.

If debugger commands time out, verify that the FPGA bitstream includes the UART debug controller and that the baud rate matches the RTL configuration.

If a serial terminal such as `minicom` reports `Offline`, that is usually a modem-control status from the USB-UART adapter. Disable hardware and software flow control, or disable modem/carrier handling for the session.
