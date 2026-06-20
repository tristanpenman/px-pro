# Agents

This directory contains an emulator and VHDL code for a simplistic game console based on the NES.

## Emulator

The code for the emulator lives in the `cpp` directory. The root level CMakeLists.txt file can be used to build the project via the `px-pro` target.

The emulator uses ImGui for the interface, but otherwise has minimal dependencies.

### Tests

The emulator includes a test suite, which should be updated to include tests for any non-GUI functionality. Run the tests by building the `test-suite` target. All tests should pass before a change can be considered complete.

## RTL

The VHDL implementation lives in the `rtl` directory. This is an ISE 14.7 Project.

Use the rtl.sh script to build the ISE project. If asked to test on a real device, flash the `px_pro.bit` file to a connected FPGA board using `flash.sh` script. Both scripts live in the `scripts` directory.

Only run the `flash.sh` script if I ask you to test on the device. Prompt me to confirm whether the change works as expected, as changes need to be manually verified.

## Documentation

Markdown files should be used for documentation. Use soft-wraps, and prefer headings that don't include numbering. Include a blank line after headings.

## Conventions

Coding conventions can be found in `notes/conventions.md`.
