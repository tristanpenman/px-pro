# ROMs

This directory will contain source code for the PX Pro BIOS, and various sample ROMs.

## Prerequisites

Building ROMs requires `make`, `ca65` and `python3`.

### Install cc65 / ca65

On macOS using Homebrew:

```bash
brew install cc65
```

On Ubuntu using `apt`:

```bash
apt install cc65
```

## BIOS

A minimal BIOS ROM that performs reset initialisation and exposes a banner in RAM:

- Writes `"PX PRO BIOS M1"` to `$0300` (null-terminated).
- Writes boot state byte `$01` to `$02FF` once init completes.
- Enters an infinite idle loop.

Build with:

```bash
make -C bios
```

This produces a `bios.bin` that can be used with the emulator, and `bios.coe` file that can be used to populate block ROM in RTL / VHDL implementation.

### BIOS M1 instruction coverage

The current BIOS (`bios.s`) uses a small subset of 6502 instructions.

The table below lists each mnemonic and the addressing mode variants required by this ROM:

| Instr | Addressing mode                                          | Notes                                                        |
|-------|----------------------------------------------------------|--------------------------------------------------------------|
| `SEI` | Implied (`IMP`)                                          | Set interrupt-disable flag during reset init.                |
| `CLD` | Implied (`IMP`)                                          | Clear decimal mode for deterministic startup.                |
| `LDX` | Immediate (`IMM`)                                        | Load loop counter / stack init value (`#$FF`, `#$00`).       |
| `TXS` | Implied (`IMP`)                                          | Copy X into stack pointer.                                   |
| `LDA` | Immediate (`IMM`), Absolute,Y (`ABY`)                    | Load constants and read banner bytes from ROM (`banner, y`). |
| `STA` | Absolute (`ABS`), Absolute,X (`ABX`), Absolute,Y (`ABY`) | Store boot state and write banner bytes into RAM.            |
| `INX` | Implied (`IMP`)                                          | Increment X in clear loop.                                   |
| `CPX` | Immediate (`IMM`)                                        | Compare X against `BANNER_LEN`.                              |
| `BNE` | Relative (`REL`)                                         | Loop back while comp/res is non-zero.                        |
| `LDY` | Immediate (`IMM`)                                        | Initialize Y index for banner copy loop.                     |
| `BEQ` | Relative (`REL`)                                         | Exit copy loop at null terminator (`0x00`).                  |
| `INY` | Implied (`IMP`)                                          | Increment Y in copy loop.                                    |
| `JMP` | Absolute (`ABS`)                                         | Enter permanent idle loop.                                   |
| `RTI` | Implied (`IMP`)                                          | Return from NMI/IRQ handlers.                                |

When CMake finds `ca65` and `ld65`, building `px-tests` also assembles the BIOS image for the integration test.

## Hello

A simple Hello World example. Writes the ASCII string "Hello World" to 0x0200.

This ROM can be built using [cc65](https://github.com/cc65/cc65), either installed locally, or via Docker.

If `cc65` is installed locally, you can run `make` directly:

```bash
make -C hello
```

To use a Docker image, you will need to start a container based on [gstolarz/cc65:alpine](https://hub.docker.com/r/gstolarz/cc65):

```bash
docker run \
  --platform linux/amd64 \
  --rm \
  -u $(id -u):$(id -g) \
  -v $PWD:/workdir \
  -it gstolarz/cc65:alpine \
  make -C hello
```

## Hex tiles (draft)

A draft test ROM that prototypes tile-based rendering using an embedded **8x8**
hexadecimal charset (`0`..`F`).

- Builds a 40x30 tile map in RAM with repeating tile IDs `0..15`.
- Stores glyphs as 1bpp rows (`8 bytes` per glyph).
- Renders into the existing 12bpp framebuffer using a black/white palette
  (`0x000` and `0xFFF`) via a software tile renderer.

Build with:

```bash
make -C samples/hextiles
```

### Additional instructions used by `hextiles.s`

Compared with `bios.s` (BIOS M1), the hex-tile sample additionally uses:

- `JSR` (subroutine calls)
- `RTS` (return from subroutine)
- `ASL` (left shifts for glyph offset / bitstream walking)
- `TAX` (move computed glyph index into X)
- `DEC` / `INC` (counter and pointer updates)
- `AND` / `ORA` (masking and index composition)
- `CMP` (pair decode and loop bound checks)
- `BEQ` (pair decode branches)
- `CLC` / `ADC` (16-bit pointer increment with carry)
