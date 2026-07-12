# RTL synthesis warnings

This note groups the warning list by root cause rather than by tool stage. The same design issue often appears more than once because XST, PAR, and Bitgen DRC look at the netlist at different points in the flow.

## Summary

The warnings fall into five groups:

- Unused compatibility ports in the imported T65 CPU core.
- A PPU line-buffer address range that is wider than the declared RAM.
- Debugger state registers that collapse away after optimization.
- T65 CPU state bits and outputs that are unused in this design.
- PPU line-buffer RAM outputs that have no loads after memory inference.

The line-buffer index warning is the one most likely to hide a simulation or hardware mismatch. Most of the others are either unused optional features, constant inputs, or optimization fallout from partially implemented subsystems.

## Unused compatibility inputs

Warnings:

```text
WARNING:Xst:647 - Input <Abort_n> is never used.
WARNING:Xst:647 - Input <P<5:2>> is never used.
WARNING:Xst:647 - Input <Mode> is never used.
WARNING:Xst:647 - Input <ppu_mem_data> is never used.
WARNING:Xst:647 - Input <clk> is never used.
```

Step by step:

1. `Abort_n` is a T65 CPU port, connected to constant `'1'` in `rtl/cpu/cpu_core.vhd`.
2. The imported T65 top-level entity exposes `Abort_n` for broader 65xx-family compatibility, but this implementation does not read it internally.
3. `P<5:2>` refers to the CPU status input bits used by the T65 microcode block. The branch decode only observes negative, overflow, carry, and zero flags, so the intermediate status bits are not needed there.
4. `Mode` is present on at least one imported CPU sub-block as a compatibility input. In this design `mode_s` is constant `"00"` for plain 6502 operation, and the T65 ALU entity declares `Mode` without using it.
5. `ppu_mem_data` enters `ppu_tile_renderer`, but the current renderer generates placeholder tile colours directly from coordinates and palette registers. `ppu_core` also drives `ppu_mem_data` to all zeroes.
6. `clk` enters `ppu_tile_renderer`, but the renderer is currently combinational. The port is reserved for a future synchronous fetch/render pipeline.

Impact:

These warnings are mostly documentation debt. They say the synthesized hardware does not contain logic for those ports. That is acceptable for intentionally unused compatibility signals, but it can be misleading when the port name describes planned behaviour, as with `ppu_mem_data` and `clk`.

Recommended handling:

1. Leave imported T65 compatibility ports alone unless you want to fork and simplify the core interface.
2. Consider adding comments near constant T65 connections in `cpu_core.vhd` saying that aborts, interrupts, and 65C02/65C816 modes are intentionally not implemented.
3. For `ppu_tile_renderer`, either remove the unused `clk` and `ppu_mem_data` ports until the memory pipeline exists, or keep them with a clear comment that they are reserved and expected to warn.

## PPU line-buffer index range

Warning:

```text
WARNING:Xst:3035 - Index value(s) does not match array range for signal <line_buffer>, simulation mismatch.
```

Step by step:

1. `ppu_line_buffer` declares `line_buffer` as `array (0 to 319)`.
2. The read address port is `read_index : std_logic_vector(8 downto 0)`, which can represent values from 0 to 511.
3. The read expression converts the full port directly: `line_buffer(to_integer(unsigned(read_index)))`.
4. In `ppu_core`, `line_buffer_read_index` is assigned from `hcounter(9 downto 1)` only while `hcounter < 640`; otherwise it is zero. That means the current top-level logic should only request entries 0 to 319.
5. XST sees the `ppu_line_buffer` entity boundary and the raw 9-bit input range. It cannot rely on every possible instantiation constraining the input to 0 to 319, so it warns that simulation and synthesis may disagree.

Impact:

This is the most important warning. If `read_index` ever reaches 320 to 511 in simulation, the VHDL array access is out of range. Hardware cannot represent that exception in the same way, so the synthesized RAM behaviour may differ from simulation. Even if the current `ppu_core` keeps the address in range, the contract is implicit and easy to break later.

Recommended handling:

1. Make the address contract explicit inside `ppu_line_buffer`.
2. Prefer changing the port type or adding a local constrained integer read address so the RAM is only indexed from 0 to 319.
3. If keeping the 9-bit port, guard the read and return black for out-of-range values, or clamp/assert in simulation and drive a defined value in hardware.
4. Re-run synthesis after the change and confirm the `Xst:3035` warning is gone.

## Debugger registers optimized away

Warnings:

```text
WARNING:Xst:2677 - Node <addr_accum_0> of sequential type is unconnected in block <debug_ctrl>.
WARNING:Xst:2677 - Node <addr_accum_1> of sequential type is unconnected in block <debug_ctrl>.
WARNING:Xst:2677 - Node <addr_accum_2> of sequential type is unconnected in block <debug_ctrl>.
WARNING:Xst:2677 - Node <addr_accum_3> of sequential type is unconnected in block <debug_ctrl>.
WARNING:Xst:1293 - FF/Latch <u_debug_ctrl/reset_notice_pending> has a constant value of 0 in block <px_pro>.
WARNING:Xst:1898 - Due to constant pushing, FF/Latch <u_debug_ctrl/reset_n_d> is unconnected in block <px_pro>.
```

Step by step:

1. `addr_accum` is a 16-bit register used while parsing serial memory commands.
2. The first three address nibbles are stored into `addr_accum(15 downto 4)`.
3. On the fourth nibble, the code assigns `addr_accum(3 downto 0)` and also directly builds `mem_addr_s <= addr_accum(15 downto 4) & hex_nibble(rx_data)`.
4. Because the low nibble register bits are never read later, XST removes `addr_accum_0` through `addr_accum_3`.
5. `reset_n_d` and `reset_notice_pending` are intended to detect a falling edge of `cpu_reset_n` and send a reset notice over UART.
6. At the top level, `cpu_reset_n` is the power-up reset generated in `px_pro`. It starts low, then goes high, and there is no later path that drives it low.
7. XST constant propagation proves the falling-edge condition never occurs in this design, so `reset_notice_pending` is constant zero and `reset_n_d` loses its only useful load.

Impact:

The `addr_accum_0..3` trimming is harmless. It just shows that the low nibble assignment is redundant.

The reset notice logic is also harmless for the current top level, but it shows that the debugger does not actually report any reset event after power-up. If a future external reset source is added, this logic may become live again.

Recommended handling:

1. Remove the redundant `addr_accum(3 downto 0)` assignment, or replace `addr_accum` with a 12-bit partial-address register to match how it is used.
2. Keep the reset-notice logic only if a real post-boot reset source is planned.
3. If the reset notice is wanted for power-up, it needs a different trigger because the current falling-edge detector cannot fire from the initial low reset state.

## T65 state trimmed by constants and unused outputs

Warnings:

```text
WARNING:Xst:1710 - FF/Latch <NMI_entered> (without init value) has a constant value of 0 in block <T65>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_15> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_14> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_13> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_12> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_11> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_10> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_9> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/S_8> of sequential type is unconnected in block <px_pro>.
WARNING:Xst:2677 - Node <u_cpu/u_t65/EF_i> of sequential type is unconnected in block <px_pro>.
```

Step by step:

1. `cpu_core` ties `IRQ_n`, `NMI_n`, `SO_n`, and `Abort_n` high.
2. With `NMI_n` permanently inactive, the T65 NMI path cannot be reached, so `NMI_entered` remains zero and is trimmed.
3. The T65 stack register `S` is 16 bits internally for wider CPU-family modes.
4. Plain 6502 operation only uses the low 8 bits of the stack pointer, and the address output forms stack addresses with a fixed high byte.
5. `cpu_core` also only exports a 16-bit address and the debug register bundle uses the stack value for observation, not for top-level control.
6. The high stack bits `S_15` through `S_8` therefore have no useful load in the final `px_pro` netlist and are removed.
7. `EF_i` drives the T65 `EF` output, but `cpu_core` does not connect that output. XST removes the internal register because nothing observes it.

Impact:

These warnings are expected for a T65 core configured as a simple 6502 with no interrupt inputs and with several compatibility outputs left unconnected. They would become suspicious only if NMI/IRQ support or 65C816-style stack behaviour was expected to work in this top level.

Recommended handling:

1. Treat these as imported-core noise while the design intentionally targets plain 6502 behaviour.
2. If interrupt support is added, reconnect real `IRQ_n`/`NMI_n` sources and confirm the `NMI_entered` warning disappears.
3. If the CPU wrapper is cleaned up later, leave unneeded T65 outputs open but document that the warnings are expected.

## PPU line-buffer loadless RAM outputs

Warnings:

```text
WARNING:Par:288 - The signal u_ppu/u_line_buffer_a/Mram_line_buffer*_RAMD_O has no load.
WARNING:Par:288 - The signal u_ppu/u_line_buffer_b/Mram_line_buffer*_RAMD_O has no load.
WARNING:Par:283 - There are 40 loadless signals in this design.
WARNING:PhysDesignRules:367 - The signal <u_ppu/u_line_buffer_*/Mram_line_buffer*_RAMD_O> is incomplete.
```

Step by step:

1. `ppu_line_buffer` is inferred as RAM from the `line_buffer` array.
2. The array stores 12-bit pixels for 320 entries.
3. ISE maps this memory into distributed RAM primitives or slices with internal output nets named like `Mram_line_buffer*_RAMD_O`.
4. The reported nets are RAM data outputs that have no load after optimization.
5. PAR reports each loadless net with `Par:288`.
6. PAR then summarizes the count with `Par:283`.
7. Bitgen or physical DRC reports the same nets again as incomplete signals with `PhysDesignRules:367`.

Impact:

These are downstream reports of the same loadless RAM-output condition. They are noisy, and they can create Bitgen DRC warnings, but they are probably a symptom of how ISE inferred or packed the line-buffer RAM rather than 40 separate logic bugs.

The important connection is that the affected nets all belong to `u_ppu/u_line_buffer_a` and `u_ppu/u_line_buffer_b`. Fixing the line-buffer RAM inference, especially the address-range warning, is the right first step before chasing individual `Mram_line_buffer*_RAMD_O` names.

Recommended handling:

1. Fix the `line_buffer` address range issue first.
2. Re-run the RTL build and check whether the loadless `RAMD_O` warnings remain.
3. If they remain, inspect the inferred RAM style in the XST report. ISE may be building wider RAM fragments than the 12-bit pixel output actually consumes.
4. If needed, make the line buffer implementation more explicit, for example by splitting colour planes or by using an ISE-friendly RAM template.

## Suggested cleanup order

1. Address `Xst:3035` in `ppu_line_buffer`. This is the only warning that explicitly mentions a possible simulation mismatch.
2. Rebuild and see whether the 40 loadless line-buffer RAM warnings change.
3. Simplify `debug_ctrl.addr_accum` so the low nibble is not registered and then discarded.
4. Decide whether `debug_ctrl` should report power-up reset, later external resets, or no reset notice at all.
5. Document or remove intentionally reserved PPU renderer ports.
6. Leave the imported T65 compatibility warnings alone unless you decide to maintain a project-specific trimmed CPU core.
