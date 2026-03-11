# Audio

Goal is to design a PX Pro audio system that sounds close to the original NES while fitting the current project architecture and Spartan-6 resource budget.

## Overview

- The top-level already cleanly composes CPU, system bus, PPU, and UART, so audio can be added as another bus-mapped peripheral.
- The current bus implementation is still minimal (RAM + ROM decode), making this the right time to introduce MMIO for APU registers.
- Planning docs already call out a “Basic audio synth” milestone.
- Notes already reserve MMIO/aperture space for audio.

## Architecture

Implement an NES-style APU model in phases:

1. Pulse channel 1
2. Pulse channel 2
3. Triangle channel
4. Noise channel
5. Optional DMC/sample playback (later)

This channel set is what gives the NES its characteristic sound.

## Register model

Expose the APU through memory-mapped registers (PX-native map, NES-like behavior):

- Duty cycle / volume / envelope controls
- Timer low/high (pitch period)
- Length counters
- Sweep (pulse channels)
- Channel enable/status

A register-first design will let emulator and RTL stay synchronized.

## Timing model

Use two timing domains conceptually:

- **Channel timers** for waveform stepping (audio pitch generation)
- **Frame sequencer** for envelope, length, and sweep updates

For first silicon, prioritize musically authentic behavior over perfect transistor-level cycle quirks.

## Mixing and DAC strategy (FPGA practical)

- Mix channels digitally into a wider internal sample (12–16 bits)
- Apply NES-like mix balance (lookup table or piecewise approximation)
- Output with 1-bit sigma-delta DAC or PWM + simple analog filtering

This is low-cost in FPGA resources and can sound convincingly NES-like.

## Integration plan (incremental)

### Phase 1 — Bus/MMIO plumbing

- Add APU register decode in `sys_bus`
- Add readable status register and writable control registers

### Phase 2 — Pulse milestone

- Implement both pulse channels
- Envelope + length counters
- Basic sweep behavior

### Phase 3 — Complete core channels

- Add triangle channel
- Add noise (LFSR-based)

### Phase 4 — Mixer/output

- Add channel mixer
- Add sigma-delta/PWM output and board pin mapping

### Phase 5 — Fidelity pass

- Sweep/envelope edge cases
- Counter reload quirks
- Optional DMC

## Emulator/RTL parity workflow

To reduce risk:

1. Implement reference APU behavior in emulator first
2. Mirror behavior in RTL
3. Compare register traces and mixed-sample snapshots
4. Add small regression tone/music tests

## Memory-map recommendation

Given PX Pro’s custom memory plan, keep a PX-native MMIO layout but preserve NES-like channel semantics. This keeps the system coherent while still producing authentic retro sound.
