# Memory

6502 address space only allows 64KB total.

## Memory Map

Assume a simple memory map like this:

```
First 8KB
$0000-$00FF  Zero Page (256B)
$0100-$01FF  Stack (256B)
$0200-$1FFF  Work RAM (7.5KB)

Second 8KB
$2000-$20FF  Core MMIO (video/audio/input/system/DMA regs)   (256B)
$2100-$21FF  Extended MMIO / debug / future expansion        (256B)
$2200-$3FFF  Aperture A (7.5KB)  [direct CPU access to audio, etc]

Third 8KB
$4000-$5FFF  Aperture B (8KB)              [direct CPU access to VRAM / optional framebuffer or tables]

Forth 8KB
$6000-$7FFF  Aperture C (8KB)              [direct CPU access to VRAM]

Fifth 8KB
$8000-$9FFF  Banked Asset Window (8KB)     [switchable ROM/RAM bank]

Sixth 8KB
$A000-$BFFF  Fixed Program ROM / RAM (8KB) [engine/common code]

Seventh/Eigth 8KB
$C000-$EFFF  Fixed Program ROM (12KB)      [main code]
$F000-$FFF9  Fixed ROM (4KB - code/tables)
$FFFA-$FFFF  Vectors (NMI/RESET/IRQ)
```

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

Used for VRAM.

Probably doesn't make sense to bank the entire 8KB range. Instead, registers could swap in the appropriate tile maps.

**For the first iteration**, start with 8x 18Kb block RAMs, no additional banking. Total = 144Kb or 18KB.

16KB is addressable to the CPU via aperture B and C
2KB for other buffers, palettes, etc
