# Memory

6502 address space only allows 64KB total.

## Memory map

The overview includes planned allocations. The implemented PPU addresses are listed below. On the FPGA, work RAM currently ends at `$07FF`, and BIOS ROM occupies `$8000–$FFFF`.

```
First 8KB
$0000-$00FF  Zero Page (256B)
$0100-$01FF  Stack (256B)
$0200-$1FFF  Work RAM (7.5KB)

Second 8KB
$2000-$20FF  Core MMIO (video/audio/input/system/DMA regs)   (256B)
$2100-$21FF  Extended MMIO / debug / future expansion        (256B)
$2200-$3FFF  Aperture A (7.5KB)  [direct CPU access to audio, etc]

Third and fourth 8KB
$4000-$5FFF  Aperture B (8KB)              [palette, tilemap, and start of tile data]
$6000-$7FFF  Aperture C (8KB)              [rest of tile data through $6817, then expansion space]

Fifth 8KB
$8000-$9FFF  Banked Asset Window (8KB)     [switchable ROM/RAM bank]

Sixth 8KB
$A000-$BFFF  Fixed Program ROM / RAM (8KB) [engine/common code]

Seventh and eighth 8KB
$C000-$EFFF  Fixed Program ROM (12KB)      [main code]
$F000-$FFF9  Fixed ROM (4KB - code/tables)
$FFFA-$FFFF  Vectors (NMI/RESET/IRQ)
```

## Current PPU memory map

These are the CPU-visible PPU addresses in both the [FPGA RTL](../rtl/ppu/ppu_core.vhd) and the [emulator](../cpp/src/ppu.h). The [FPGA system bus](../rtl/sys/sys_bus.vhd) routes `$2000–$20FF` to the PPU for registers and `$4000–$6817` for graphics memory. The PPU currently defines two scroll registers.

| Address range | Size  | Use                                                         |
| ------------- | ----- | ----------------------------------------------------------  |
| `$2000`       | 1 B   | Horizontal scroll in pixels                                 |
| `$2001`       | 1 B   | Vertical scroll in pixels                                   |
| `$4000–$4017` | 24 B  | 16 packed RGB444 palette entries                            |
| `$4018–$4817` | 2 KiB | 64×32 tilemap with one tile ID per cell                     |
| `$4818–$6817` | 8 KiB | 128 8×8 tile patterns with one palette index byte per pixel |

Tilemap cells are stored in row order with a stride of 64 bytes. Each tile pattern occupies 64 bytes in row order. Tile data spans both graphics apertures, with `$5FFF` followed by `$6000` as consecutive tile-data bytes.

## Zero Page

$0000-$00FF Zero Page

Use this aggressively (6502 superpower). Suggested conventions:
$00-$1F: temp scratch / compiler temps
$20-$5F: engine pointers (src, dst, object ptrs, etc.)
$60-$9F: current subsystem state (video/audio/input)
$A0-$EF: game-specific hot vars
$F0-$FF: IRQ/NMI communication flags

## Aperture A

Reserved for audio, or other IO.

## Aperture B and C

The current graphics allocation uses 10 KiB plus 24 bytes. `$6818–$7FFF` remains available for future graphics memory, such as additional VRAM, a framebuffer, or tables.

For future expansion, registers could select tilemaps without banking an entire 8 KiB aperture.

The proposed full allocation is eight 18 Kib block RAMs, for 18 KiB total. With a flat map, the CPU could address 16 KiB through apertures B and C, leaving 2 KiB for internal buffers, palettes, or other video state.
