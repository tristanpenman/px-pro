# Learnings

Dumb questions that I asked ChatGPT while researching this project...

### In the T65 6502 core for VHDL, why are some ports named with a _n suffix?

In a lot of 6502/retro cores (including T65), a _n suffix means the signal is active-low ("negative true").

So:

* `reset_n` = reset is asserted when the signal is 0
* `irq_n`, `nmi_n` = interrupt is asserted when the signal is 0
* `we_n` (or similar) = write enable asserted when 0
* `cs_n` = chip select asserted when 0

### What is the DI input on the T65 6502 responsible for?

On a real 6502 there isn’t a separate "DI" pin — there’s a single 8-bit bidirectional data bus (D0–D7).

In VHDL cores (including T65/T65C02 variants), that bidirectional bus is often split into:

* DI = Data In to the CPU core (what the CPU reads from memory / peripherals)
* DO = Data Out from the CPU core (what the CPU writes to memory / peripherals)
* Plus control like R/W (or we_n) to say whether the current bus cycle is a read or write

### How can I find out how many clock cycles various illegal instructions require on the 6502?

To get cycle counts for "illegal" (undocumented) 6502 opcodes, you basically have to pick the exact CPU variant first, then use a complete opcode+timing table (and ideally validate with a test suite), because a few opcodes are unstable and some timings include conditional penalties (page crossings, etc.).

Common variants:

* NMOS 6502 (original MOS)
* 6510 (C64)
* 2A03 (NES; no decimal mode)
* 65C02 (CMOS; many "illegal" opcodes disappear / become NOPs)

Use a table that includes all 256 opcodes with cycles.

Good "one-stop" references:

* Visual6502 "all 256 opcodes" table (opcode, mnemonic, addressing mode, cycles) - [link](https://www.nesdev.org/wiki/Visual6502wiki/6502_all_256_Opcodes)
* NESdev CPU unofficial opcodes (great for the NES/2A03 angle; also links into related timing resources) - [link](https://www.nesdev.org/wiki/CPU_unofficial_opcodes)
* Masswerk’s illegal opcode write-up includes bytes + cycles for the common undocumented mnemonics across addressing modes - [link](https://www.masswerk.at/nowgobang/2021/6502-illegal-opcodes)
* For C64/6510, the No More Secrets PDF has a reference chart + cycle-by-cycle breakdown for illegal addressing modes - [link](https://hitmen.c02.at/files/docs/c64/NoMoreSecrets-NMOS6510UnintendedOpcodes-20162412.pdf)

Another handy PDF-style cheat sheet (bytes/cycles/flags per undocumented op) - [link](https://c74project.com/wp-content/uploads/2020/04/c74-6502-undocumented-opcodes.pdf)
