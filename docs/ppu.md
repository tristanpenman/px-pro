# PPU

What is the purpose of the PPU? It allows for the fast composition of multiple graphical elements (e.g. sprites), based on pixel data stored in main memory, and controlled using configuration that is stored either in memory, or in registers.

Avoids the need for full framebuffers by using line-based buffering.

## Memory

BRAM calculations:

* 32 × 18 Kb BRAMs
* Each BRAM is 18 * 1024 = 18,432 bits
* Total = 32 × 18,432 = 589,824 bits ≈ 576 “Kbit”

In bytes:
* 589,824 / 8 = 73,728 bytes ≈ 72 KB

## Tiles

Without palettes:

* ~768 tiles @ 12-bpp (4096 colours)

With 3-bpp indexed palette:

* ~3,072 tiles @ 3-bpp (8 colours)

## Output

Native resolution will be 640x480, but logical is 320x240:

* Run standard 640×480 VGA timings
* Derive logical 320×240 coords via x>>1 and y>>1

Implement an NES-like tile + sprite PPU with indexed colour, rendered on the fly.
