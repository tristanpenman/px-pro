# PPU

The PX Pro PPU draws a scrolling background from 8×8 tiles. The emulator renders a 320×224 logical frame directly from PPU memory. The FPGA generates 640×480 VGA output and uses two scanline buffers. Its tile-fetch pipeline is planned to display the same logical frame at 2× scale.

## Data format

The [PPU memory map](memory.md#current-ppu-memory-map) gives the CPU-visible addresses for the scroll registers, palette, tilemap, and tile patterns.

- The **tilemap** is a row-major grid of 64×32 cells. Each cell holds one byte that selects a tile ID from 0 through 127.
- **Tile data** contains 128 patterns of 8×8 pixels. Each pixel occupies one byte and selects a palette entry from 0 through 15. A tile occupies 64 bytes in row order.
- The **palette** contains 16 packed RGB444 colours in 24 bytes. Each pair of entries uses three bytes. The first entry occupies the first byte and the low nibble of the middle byte. The second entry occupies the high nibble of the middle byte and the last byte. In an unpacked colour, bits 11–8 are red, bits 7–4 are green, and bits 3–0 are blue.
- The **scroll registers** give the horizontal and vertical offsets in logical pixels. For the 320×224 viewport, the emulator clamps X to 192 and Y to 32 so the viewport stays within the 512×256 tilemap.

## Current implementation

The [emulator renderer](../cpp/src/ppu.cc) reads the tilemap, tile data, and palette to generate an RGB888 framebuffer. It expands each four-bit colour channel to eight bits by multiplying by 17. The [BIOS](bios.md#text-display) uses the same tilemap to display text.

On the FPGA, [`ppu_core`](../rtl/ppu/ppu_core.vhd) owns the scroll registers and palette and exposes the tilemap and tile-data block RAMs to the CPU. [`ppu_vga`](../rtl/ppu/ppu_vga.vhd) advances the scan counters, generates sync and blanking, and outputs RGB444 pixels from the selected [line buffer](../rtl/ppu/ppu_line_buffer.vhd). The [current tile renderer](../rtl/ppu/ppu_tile_renderer.vhd) fills the buffers with a coordinate-based test pattern using the first four palette entries. Both graphics RAMs currently have a single CPU port.

## Planned FPGA tile renderer

### Pixel lookup

The renderer will use the same lookup as the emulator. For a logical pixel at `(x, y)`, use the clamped scroll offsets to locate the source tile and the pixel within it. The indexes below are relative to the start of each RAM.

```text
source_x = x + scroll_x
source_y = y + scroll_y

tile_x = source_x / 8
tile_y = source_y / 8
pixel_x = source_x mod 8
pixel_y = source_y mod 8

tile_id = tilemap[tile_y * 64 + tile_x]
palette_index = tile_data[tile_id * 64 + pixel_y * 8 + pixel_x]
rgb444 = unpack_palette_entry(palette_index)
```

### Scanline buffers

Each buffer holds 320 RGB444 pixels. The VGA output repeats each pixel horizontally and displays each buffer for two physical scanlines. The pre-render scanline at vertical counter 524 fills buffer A with logical row 0. During display, the renderer fills the inactive buffer once per pair of VGA scanlines with the next logical row. The buffers exchange roles at the start of the next pair.

Logical rows 0–223 occupy physical rows 0–447. Physical rows 448–479 output black. The [VGA timing](../rtl/ppu/ppu_timing.vhd) remains 800 clocks per scanline and 525 scanlines per frame, including blanking.

### Fetch timing

Give each graphics RAM a dedicated synchronous renderer read port alongside the CPU read/write port. Separate tilemap and tile-data ports allow the renderer to fetch ahead while the VGA output reads the other line buffer.

With one clock of latency per RAM read and a combinational palette lookup, a pixel request advances as follows.

| Rising edge | Operation                                                     |
| ----------- | ------------------------------------------------------------- |
| `h = 0`     | Sample the tilemap address for the first pixel.               |
| `h = 1`     | Use the returned tile ID to sample the tile-data address.     |
| `h = 2`     | Write the first RGB444 pixel and start the next tilemap read. |

Carry the in-tile coordinates, valid bit, and destination buffer to the pipeline stages that use them. Start one request every two VGA clocks. The final request starts at `h = 638` and writes at `h = 640`, so let it drain before resetting the line-buffer write index at the end of the scanline.

## Verification

Feed the same tilemap, patterns, palette, and scroll values to the emulator and RTL simulation. Compare each logical RGB444 pixel with the corresponding emulator pixel after accounting for channel expansion. Start with a small pattern to catch tile boundaries and scroll alignment, then compare a full frame.

Check that each rendered row gets exactly 320 writes, including the final write at `h = 640`. Use a high-numbered tile to exercise tile data above `$5FFF`. Use the BIOS banner as an integration check. At zero scroll, the top row of the first `P` starts at logical `(8, 8)` and contains six white pixels followed by two black pixels. See the [FPGA plan](../PLAN.md#fpga) for the implementation and simulation tasks.

## Future extensions

- Per-layer scrolling and raster effects, including scanline interrupts.
- Sprites, priority compositing, and transparent palette indices.
- Tile flipping and other per-tile attributes.
- More tile patterns and bank switching.
