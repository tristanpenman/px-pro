# PX Debug

A command line debugger for the PX Pro hardware. It talks to the FPGA over the UART debug interface and provides a small REPL for halting,
running, stepping, reading memory, writing memory, and loading binary files.

## Build

Build the debugger with CMake:

```bash
cmake --build build --target px-debug
```

The executable is written to the configured CMake build directory. For the default build directory, run it as `./build/px-debug`.

## Connect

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

## Command Line Options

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

## REPL Commands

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

## Troubleshooting

If connecting fails, check that the device path or COM port is correct and that no other terminal program is using it.

If commands time out, verify that the FPGA bitstream includes the UART debug controller and that the baud rate matches the RTL configuration.

If a serial terminal such as `minicom` reports `Offline`, that is usually a modem-control status from the USB-UART adapter. Disable hardware and software flow control, or disable modem/carrier handling for the session.
