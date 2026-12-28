# BIOS

The PX Pro BIOS initialises the machine at reset and writes `PX PRO BIOS M1` to the PPU background tilemap. The [BIOS source](../roms/bios/bios.s) contains the reset handler, text routines, and banner. The [font data](../roms/bios/font.inc) is assembled into the same ROM image. See the [ROM build instructions](../roms/README.md#bios) for producing `bios.bin` and `bios.coe`.

## ROM layout

The [linker configuration](../roms/bios/bios.cfg) produces a 32 KiB image mapped at `$8000–$FFFF` in the FPGA. The `CODE` segment holds the reset handler, interrupt handlers, and text routines. `RODATA` holds the banner, precomputed tilemap row addresses, and font. The linker checks that both segments fit within `$8000–$87FF`, the range the emulator exposes for ordinary ROM reads.

The `VECTORS` segment starts at `$FFFA` and holds the NMI, reset, and IRQ/BRK vectors in that order. The reset vector points to `reset`, and the NMI and IRQ/BRK handlers each return with `RTI`. The `ZEROPAGE` segment reserves six scratch bytes for the text routines, including the two-byte `text_source` and `text_target` pointers.

## Reset sequence

1. Disable maskable interrupts, clear decimal mode, and set the stack pointer to `$FF`.
2. Write `$00` to the boot-state byte at `$02FF`. Clear the 32-byte buffer at `$0300–$031F` and copy the banner into it. The cleared bytes supply the null terminator and padding.
3. Call `text_init`, then use `text_puts_at` to write the same banner from ROM at zero-based row 1, column 1.
4. Write `$01` to `$02FF` once initialisation and the tilemap writes are complete, then enter the idle loop.

## Text display

The text routines use the [PPU background layout](../cpp/src/ppu.h). At zero scroll, the 320×224 logical viewport shows the top-left 40×28 cells of a 64×32 tilemap. Each cell holds one glyph ID, so changing a character takes one tilemap write after the font is loaded.

| Address range | BIOS use                                                                                                                                        |
| ------------- | ----------------------------------------------------------------------------------------------------------------------------------------------- |
| `$2000–$2001` | Horizontal and vertical scroll. `text_init` sets both to zero.                                                                                  |
| `$4000–$4017` | Packed RGB444 palette. The first three bytes `$00`, `$F0`, `$FF` set entry 0 to black (`$000`) and entry 1 to white (`$FFF`).                   |
| `$4018–$4817` | 64×32 tilemap. The address of a cell is `$4018 + row * 64 + column`.                                                                            |
| `$4818–$6817` | 128 tile patterns. Each 8×8 tile uses 64 bytes, with one palette index per pixel in row order. The address of a tile is `$4818 + tile_id * 64`. |

### Font initialisation

`text_init` sets the scroll registers and text colours, clears the tilemap to tile 0 (space), and uploads the font. The ROM stores printable ASCII `$20–$7E` in order, using eight bytes per glyph. Bit 7 is the leftmost pixel in each row. The routine expands each bit to palette index 0 or 1. The 95 glyphs occupy 760 bytes in ROM and 6,080 bytes in tile RAM (`$4818–$5FD7`).

### Writing strings

`text_puts_at` takes the zero-based column in A, the zero-based row in X, and a pointer to a null-terminated string in `text_source`. Call it with decimal mode clear and the font already loaded. The routine preserves `text_source` and clobbers A, X, Y, flags, `text_target`, and `text_column`.

The routine looks up the start address of the requested tilemap row and adds the column. It writes each printable ASCII byte as `ASCII - $20` and maps unsupported bytes to the `?` tile. A `$00` byte ends the string. The routine returns immediately if the starting position is outside the 40×28 viewport and stops at the right edge of the row.

## Remaining FPGA work

The emulator renders the BIOS banner, and the FPGA bus supports CPU reads and writes across the full graphics range. The [FPGA renderer](../rtl/ppu/ppu_tile_renderer.vhd) still displays a palette test pattern. The remaining work is to add renderer read ports, pipeline tile and palette fetches into the line buffers, and match the emulator’s 320×224 viewport.

Verify BIOS boot and glyph pixels in RTL simulation, then verify the banner on the FPGA display. A separate tile-data test above `$5FFF` covers the upper portion of the graphics range, since the BIOS font upload ends at `$5FD7`. The [project plan](../PLAN.md#fpga) tracks the simulator and renderer tasks.
