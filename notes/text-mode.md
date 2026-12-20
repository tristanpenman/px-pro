# Text-mode output

I want to use the PPU background layer to display BIOS text. This is pretty simle - store an 8×8 monochrome font in BIOS ROM, expand it into tile graphics at reset, and display strings by writing glyph IDs to the tilemap. Once the font is loaded, changing a character takes one tilemap write.

The first milestone displays `PX PRO BIOS M1` on a black background. Position-based output is enough for the banner and basic status messages. Cursor movement, wrapping, and scrolling can follow when the BIOS needs them.

## Video layout

Use the layout implemented by the [emulator PPU](../cpp/src/ppu.h) and its [background renderer](../cpp/src/ppu.cc).

| Address range   | BIOS use                                                                                                                   |
| --------------- | -------------------------------------------------------------------------------------------------------------------------- |
| `$2000`–`$2001` | Set horizontal and vertical scroll to zero.                                                                                |
| `$4000`–`$4017` | Set palette entry 0 to black (`$000`) and entry 1 to white (`$FFF`). The first three packed bytes are `$00`, `$F0`, `$FF`. |
| `$4018`–`$4817` | 64×32 tilemap with one byte per cell. With zero scroll, the top-left 40×28 cells are visible.                              |
| `$4818`–`$6817` | 128 tile patterns. Each 8×8 tile uses 64 bytes, one palette index per pixel, stored in row order.                          |

The tilemap address for a zero-based row and column is `$4018 + row * 64 + column`. The row stride is 64 bytes. The tile data address for a glyph is `$4818 + glyph_id * 64`.

Store printable ASCII `$20`–`$7E` in order in ROM, using eight bytes per glyph and bit 7 as the leftmost pixel in each row. The 95 glyphs occupy 760 bytes in ROM and 6,080 bytes when expanded. Use `ASCII - $20` as the glyph ID, so the space character is tile 0. Use `?` for unsupported bytes and reserve byte `$00` as the string terminator.

## BIOS routines and reset

- `text_init` zeros the scroll registers, sets the text palette, uploads the font, and fills the tilemap with space tiles. For each font bit, write palette index `0` or `1` to PPU tile memory.
- `text_puts_at` takes the zero-based column in A, the zero-based row in X, and the pointer to a null-terminated string in `text_source`, a two-byte zero-page location. Call with decimal mode clear. The routine preserves `text_source` and clobbers A, X, Y, flags, `text_target`, and `text_column`. It returns without writing for a starting position outside the 40×28 screen and stops at the terminator or column 40, whichever comes first.
- In [BIOS reset](../roms/bios/bios.s), retain the boot-state byte at `$02FF` and the zero-filled banner buffer at `$0300`. Initialise the stack before calling the text routines. Use the same banner string for the RAM copy and on-screen output at row 1, column 1. Set `$02FF` to `$01` after both are complete, then enter the existing idle loop.

## Implementation plan

### BIOS and emulator

1. Add the font and routines under `roms/bios`, and wire them into reset. Build with `make -C roms/bios` to produce `bios.bin` for the emulator and `bios.coe` for the FPGA ROM. Check the linker map to confirm that all executable code and font data used at boot fit within `$8000`–`$87FF`. The [emulator bus](../cpp/src/bus.cc) only exposes that portion of the ROM to ordinary CPU reads.
2. Add an integration test to `px-tests` that loads the assembled `bios.bin`, resets the CPU, and runs with a cycle limit until `$02FF` reaches `$01`. Check the null-terminated RAM banner, the expected glyph IDs at their tilemap addresses, and a foreground and background pixel in the rendered image. Exercise `text_puts_at` with a nonzero row, an unsupported byte, and a string that reaches the right edge to cover the row stride, fallback glyph, and clipping.
3. Build `px-emu` without warnings, run `px-tests`, and load `bios.bin` in the emulator to inspect the banner.

### FPGA video and boot ROM

1. Extend [the system bus](../rtl/sys/sys_bus.vhd) to route the full PPU graphics range through `$6817`. It currently routes `$4000`–`$5FFF`. The compact BIOS font fits within that aperture, but the emulator's complete 128-tile layout extends beyond it.
2. Add CPU-writable tilemap and tile graphics RAM to [the PPU core](../rtl/ppu/ppu_core.vhd), with a renderer read port. Use the existing double line buffers and replace [the renderer's palette test pattern](../rtl/ppu/ppu_tile_renderer.vhd) with tilemap, tile pixel, and palette fetches. Account for synchronous RAM read latency and match the emulator's 320×224 logical viewport so the BIOS has the same visible text grid on each target.
3. Simulate graphics writes and verify the rendered pixels against the emulator using the same tilemap, font, and palette data. Include a glyph on a nonzero tile row and a glyph that uses tile graphics above `$5FFF` to check the stride and expanded bus decode.
4. Regenerate the [ISE BIOS ROM core](../rtl/project/ipcore_dir/rom_bios.xco) from the new `bios.coe` and build with `scripts/rtl.sh`. When device testing is requested, flash the generated bitstream with `scripts/flash.sh` and ask the user to verify the banner on the VGA display.
