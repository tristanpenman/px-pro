# CPU

The CPU for this project should be relatively simple, and effectively an 8-bit CPU.

## Options

From my initial research, there are three viable options:

* 6502
* Z80
* MicroBlaze

### 6502

Simple 8-bit CPU with relatively short instruction cycle counts. Conducive to timing-dependent graphical effects.

Typical FPGA 6502 core (e.g. Arlet’s 6502, T65):

* ~700–1,500 LUTs
* ~500–1,000 flip-flops

At the lower end if you keep it simple (no extra debug, no illegal opcodes, minimal wait-state logic). At the higher end if you add extras (BCD support, full undocumented opcodes, bus adapters, etc.).

On an LX9 (5,720 LUTs) that’s roughly 10–25% of the LUTs for the CPU.

Drawbacks: Not really feasible to program with anything other than 6502 assembly.

### Z80

Typical Verilog Z80 core (e.g. T80, TV80):

* ~1,000–2,000 LUTs
* ~800–1,500 flip-flops

Z80 is a bit more complex (richer instruction set, more internal state), so it generally costs more LUTs than a 6502.

Again, on an LX9 you’re looking at roughly 15–35% of the LUTs depending on how feature-complete the core is.

Drawbacks: Harder to emulate, less active community.

### MicroBlaze

A MicroBlaze soft CPU is a synthesizable processor core from Xilinx/AMD that you drop into the programmable fabric of their FPGAs.

If we use a microcontroller-style MicroBlaze configuration:

- No MMU, no caches, no FPU, minimal debug.
- Small on-chip BRAM program/data memory (e.g. 8–32 KB) eats a few BRAM blocks but no extra LUTs

Then we would expect to use on the order of ~600–800 LUTs.

Drawbacks: Proprietary

## Choice

I've decided to go with the 6502 for now. Here is my thinking:

* Although I will use an existing IP core for the FPGA design, the emulator will feature a hand-rolled CPU core. This will benefit from the implementation being simple.
* Programming in assembly is both a pro and a con. A positive is that it means fewer layers to traverse when debugging. Negative is that there aren't really any higher level languages supported.
* I would like to also use more of the FPGA resources to implement a powerful sprite engine, which will reduce load on the CPU.
