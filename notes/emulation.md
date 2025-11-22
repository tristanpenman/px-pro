# Emulation

Notes on NES-style emulation based on OneLoneCoder's [NES Emulator From Scratch](https://www.youtube.com/playlist?list=PLrOv9FMX8xJHqMvSGB_9G9nZZ_4IgteYf) series.

## CPU and Bus

Simplest CPU schematic:

    clk        ┌─────────┐   addr
    ---------> |         | --------> (16 bits)
               |         |   data
               |   CPU   | <-------> (8 bits)
               |         |   r/w
               |         | --------> (1 bit)
               └─────────┘

CPU is connected to memory and other device via a bus:

    ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌───────
    |   CPU   | |    ?    | |    ?    | |    ?    | |  XXX
    └─────────┘ └─────────┘ └─────────┘ └─────────┘ └───────
     A| D| R|       w|         rw|          r|
      |  |  |        |           |           |
    ┌──────────────────────────────────────────────────────┐
    |                         Bus                          |
    └──────────────────────────────────────────────────────┘
    0x0000                                            0xffff

The CPU can read from, or write to, arbitrary 16-bit addresses. Reads and writes are 8-bits in size. Some devices attached to the bus may be read-only, some may be write-only, and others may even be read/write. Unmapped portions of the address space constitute no-ops writes, and invalid reads.

For example, in the diagram above, there is an unmmaped range near the top of memory.

### CPU Registers

8-bit registers:

* A: Accumulator
* X: General purpose
* Y: General purpose

We also have:

* Stack pointer (8-bits)
* Program counter (16-bits)
* Status register (8-bits)

Status bits:

* Carry bit
* Zero bit
* Disable Interrupts
* Decimal mode (maybe unused)
* Break
* Unused
* Overflow (discussed later)
* Negative

### Adressing Modes

IMP
IMM
ZP0
ZPX
ZPY
REL
ABS
ABX
ABY
IND
IZX
IZY

### Main Loop

1. Read byte @ PC
2. Opcode[byte] -> addressing mode & cycle count
3. Read 0, 1, or 2 bytes depending on addressing mode
4. Execute
5. Wait for cycles to complete
