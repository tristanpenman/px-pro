# VHDL

Some useful advice when writing VHDL.

## Standardise code style

Two space indentation instead of tabs, lowercase keywords, snake_case entity names, etc.

## Prefer IEEE numeric_std

It's a common mistake to include `STD_LOGIC_UNSIGNED` / `STD_LOGIC_ARITH`, which are non-standard and conflict with `numeric_std` semantics, especially once you start mixing signed/unsigned math and type conversions (e.g., flashy_lights, segment_counter, simple_vga, and volume_control).

Migrating to `numeric_std` forces explicit typing (unsigned, signed), prevents accidental latch inference, and makes the code portable to current synthesis tools.

## Clock enables instead of deriving clocks from data bits

Avoid treating counter bits (or other signals such as VSYNC pulses) as clocks.

This approach creates multiple asynchronous clock domains and violates FPGA clock routing rules. Keep everything synchronous to the board clock, add clock-enable signals when you need slower updates, and register joystick inputs in that same clock domain.

## De-duplicate common logic with reusable packages and generics

Instead of copying constants across multiple designs, factor recurring structures into shared packages (e.g. a `vga_timing_pkg` with records for 640×480/800×600) so that updates happen in one place and to avoid cloning files across different parts of the project.

## Strengthen verification

Modules should have a testbench where possible. Try to do more than driving a single input vector before halting, as that leads to virtually no coverage. Creating self-checking testbenches for each module (especially timing-sensitive ones like VGA controllers) will help catch regression bugs early and document intended behavior.

Consider adding simple assertions/scoreboards and running them under a modern simulator (GHDL, Questa, etc.).
