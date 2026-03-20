# PPU

This document proposes a minimal PPU that is easy to emulate and later map into RTL. The goal is to get deterministic tile rendering working quickly, then add more complex features.

## Scope (v0)

- Background-only renderer (no sprites yet).
- Fixed **8x8 tiles**.
- **Indexed colour tile pixels**.
- Each background tile selects **1 of 4 palettes**.
- Each palette contains **8 colours**.
- Logical resolution: **320x240** (40x30 tiles).
- Output path continues to target current VGA timing strategy.

This means each pixel is 3-bit colour index inside a tile, then expanded through a palette LUT into final RGB.

## Data model

### Tile pattern memory (CHR)

- Stores tile pixel data.
- Tile size: 8x8 @ 3 bpp = 64 pixels x 3 bits = **192 bits = 24 bytes per tile**.
- Addressing:
  - `tile_id` chooses base tile.
  - `fine_y` (0..7) chooses row.
  - `fine_x` (0..7) chooses pixel within row.

Suggested packed layout per tile:
- 8 rows x 3 bytes/row (24 bytes total).
- Per row, 8 pixels x 3 bits packed into 24 bits.

### Name table (tile map)

For a 40x30 screen:
- 1200 tile entries.

Each entry:
- `tile_id`: 8 bits (256 tiles initially).
- `palette_id`: 2 bits (0..3).
- optional spare bits for future flags (priority/flip/etc).

Suggested v0 entry size: **16 bits**:
- `[7:0] tile_id`
- `[9:8] palette_id`
- `[15:10] reserved`

### Palette RAM

- 4 palettes x 8 colours = 32 colour entries total.
- Each entry stores final output colour (choose a hardware-friendly format).
- Suggested v0 format: **RGB332 (8-bit)** to keep memory and wiring simple.

Total palette storage:
- 32 x 8 bits = 256 bits (very small, register or tiny BRAM).

## Rendering pipeline (emulator)

Per output pixel `(x, y)` in 320x240 logical space:

1. Compute tile-space coords:
   - `tile_x = x >> 3`
   - `tile_y = y >> 3`
   - `fine_x = x & 7`
   - `fine_y = y & 7`
2. Fetch name table entry at `tile_y * 40 + tile_x`.
3. Read tile row data from CHR using `tile_id` + `fine_y`.
4. Extract 3-bit pixel index using `fine_x`.
5. If index is transparent (optional later), handle; in v0 background-only it is opaque.
6. Use `palette_id` + pixel index to fetch RGB from palette RAM.
7. Send RGB to scanline/framebuffer output.

Keep this path pure and stateless (except memory), so emulator output is directly comparable to RTL cycle traces.

## Memory budget

Example v0 budget:

- CHR: 256 tiles x 24 B = **6,144 B**
- Name table: 1200 entries x 2 B = **2,400 B**
- Palette RAM: 32 B (if RGB332)

Total ~8.6 KB (+ alignment/implementation overhead), comfortably small for both emulator and FPGA BRAM.

## Memory map

Expose simple memory-mapped regions:

- `PPU_CHR` base: tile pattern bytes.
- `PPU_NAMETABLE` base: 40x30 tile descriptors.
- `PPU_PALETTE` base: 32 packed colours.
- `PPU_CTRL`:
  - enable bit
  - optional base bank selects for future expansion

No scrolling, sprites, IRQs, or raster effects in v0.

Scrolling and sprite flipping will be a faster follow in v1.

## Bring-up plan

1. Hardcode one palette and one tile in emulator to validate fetch/indexing.
2. Render full 40x30 map from RAM.
3. Add palette selection per tile (2-bit palette_id).
4. Add test ROM pattern set (checkerboard, gradients, glyphs).
5. Freeze binary formats before RTL implementation.

## RTL implementation

### Timing generator

- Existing VGA timing block provides `pixel_x`, `pixel_y`, active-video flag.
- Convert to logical 320x240 coordinates (or run native 320x240 timing if desired later).

### Background fetch unit**

- Computes `tile_x/tile_y/fine_x/fine_y`.
- Reads name table entry.
- Reads tile row from CHR RAM.
- Extracts 3-bit pixel index.

### Palette lookup unit

- Concatenate `palette_id` and pixel index to form 5-bit LUT address.
- Return RGB332 (or expanded DAC width).

### Pixel output stage

- Register final colour for timing closure.
- Drive VGA RGB outputs.

### Memory mapping in RTL

- Implement CHR and name table as dual-port BRAM where possible:
  - Port A: CPU writes/reads.
  - Port B: PPU fetches.
- Palette can be small distributed RAM/register file.
- Reserve unused descriptor bits now to avoid format churn later.

### Pipeline timing (simple first cut)

A 2-3 cycle pixel pipeline is acceptable:

- Cycle N: derive tile coords and read name table.
- Cycle N+1: read CHR row / extract pixel index.
- Cycle N+2: palette lookup and output register.

Compensate by delaying sync/blanking signals equally.

### Verification

- Build a shared reference test that feeds identical CHR/name/palette memory images to:
  1) emulator renderer
  2) RTL simulation
- Compare produced scanlines/pixels for exact match.
- Start with a tiny viewport (e.g. 16x16) then scale to full frame.

## Future work (post-v0)

- Per-layer scrolling.
- Sprites and priority compositing.
- Transparent colour index semantics.
- Tile flipping / attribute bits.
- Larger tile index space and bank switching.
- Scanline interrupts/effects.
