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

The BIOS displays `PX PRO BIOS M1` using the PPU background tilemap. It also copies the null-terminated banner to RAM at `$0300`, sets the boot state at `$02FF` to `$01`, and enters an idle loop. See [BIOS text output](../notes/text-mode.md) for the layout and calling convention.

Build from the repository root with:

```bash
make -C roms/bios
```

This produces `bios.bin` for the emulator and `bios.coe` for the FPGA ROM core. When CMake finds `ca65` and `ld65`, building `px-tests` also assembles a BIOS image for the integration tests.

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
