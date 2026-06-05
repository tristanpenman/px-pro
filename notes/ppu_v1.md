# PPU v1

The RTL has a very small PPU surface at the moment: just ppu_core wrapping ppu_vga.

The current bus does not expose PPU register or graphics memory ranges yet, so tile/palette support is more than a drop-in renderer: it needs a PPU memory/register endpoint on the system bus plus a renderer that can read that state without fighting the CPU.

Design around that constraint.

## Architecture

A good first RTL architecture is:

### Modules

- ppu_vga: owns VGA timing only, outputs current visible pixel coordinate and consumes a 12-bit pixel.
- ppu_line_buffer: double buffer, 2 x 320 x 12-bit, one line displayed while the other is prepared.
- ppu_tile_renderer: fills the inactive line buffer from scroll registers, palette RAM, tilemap RAM, and tile-data RAM.
- ppu_core: owns PPU registers/memory interface and wires VGA + renderer together.

### Memory Layout

Match the C++ model:

- $2000: scroll X, 8-bit
- $2001: scroll Y, 8-bit
- $4000..$400F: palette bytes
- $4010..$480F: tilemap, 64 x 32
- $4810..: tile data, 256 x 8 x 8

For RTL, store palette/tilemap/tile data inside ppu_core initially as inferred RAM arrays.

Later replace them with Xilinx block RAM IP if timing or synthesis needs it.

### Line Buffer Flow

For each VGA-visible output line:

1. ppu_vga displays line N by reading buffer A.
2. ppu_tile_renderer prepares line N + 1 into buffer B.
3. At the next visible line boundary, swap buffers.
4. During blanking or non-visible lines, output black.

The line buffer stores final colour:

```vhdl
type line_buffer_t is array (0 to 319) of std_logic_vector(11 downto 0);
```

## Renderer Math

For each output pixel x on a prepared line:

```
source_x = x + scroll_x
source_y = line_y + scroll_y

tile_x = source_x / 8
tile_y = source_y / 8
tile_px_x = source_x mod 8
tile_px_y = source_y mod 8

tile_id = tilemap[tile_y * 64 + tile_x]
palette_index = tile_data[tile_id * 64 + tile_px_y * 8 + tile_px_x]
rgb12 = unpack_palette_entry(palette_index)
line_buffer[x] = rgb12
```

Clamp or wrap scroll the same way as C++:

- X valid range: 0..192
- Y valid range: 0..32

### Important Timing Point

One pixel per clock is too tight if every pixel requires:

- tilemap read
- tile-data read
- palette read
- line-buffer write

With synchronous block RAM, that is multiple cycles of latency. But you have time: VGA is 640x480, while the logical framebuffer is 320x224. At 25 MHz, a full VGA line is 800 clocks. Rendering 320 pixels with a small 3-stage pipeline fits comfortably.

A practical renderer pipeline:

- cycle 0: compute source coords, request tilemap
- cycle 1: receive tile id, request tile pixel
- cycle 2: receive palette index, request/unpack palette
- cycle 3: write rgb12 to inactive line buffer

## First Implementation Milestone

Implement in this order:

1. Refactor ppu_vga so colour comes from an input pixel instead of generated test pattern.
2. ~~Add ppu_line_buffer with test-pattern fill logic, proving buffer swap works.~~
3. ~~Add PPU bus ranges to sys_bus/ppu_core.~~
4. Add palette RAM and palette unpacking.
5. Add tilemap/tile-data RAM and the line renderer.
6. Add scroll registers.

The line-buffer-first approach is the right move. It keeps VGA timing simple and gives the tile renderer a whole scanline of slack instead of forcing rendering directly in the visible pixel path.
