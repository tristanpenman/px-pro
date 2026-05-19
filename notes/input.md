# Input

Use an NES-like latch/shift design so software can poll controllers through normal CPU reads.

## MMIO

### Behavioral model

- CPU writes to an input strobe register.
  - Writing bit0 = 1 keeps controller polling in "latched" mode.
  - Transition from 1 -> 0 captures current button state and arms serial shifting.
- CPU reads from port registers to fetch one button bit per read (LSB first).
- After all bits are shifted out, reads return 1 (same compatibility behavior used by NES software).

### Register map

Keep registers in the core MMIO range used for emulator/FPGA parity:

- `$2008` INPUT_STROBE (write/read)
  - bit0: strobe
  - other bits reserved (read as 0 for now)
- `$2009` INPUT_PORT0 (read)
- `$200A` INPUT_PORT1 (read)
- `$200B` INPUT_STATUS (read)
  - bit0: framebuffer-focused (1 = focused)
  - bit1: host window-focused (1 = focused)
  - bit2: controller connected (port0)
  - bit3: controller connected (port1)

### Button encoding

Use one canonical 8-bit button layout so different physical controllers can map into it:

`A, B, Select/Mode, Start, Up, Down, Left, Right` (bit0..bit7)

Notes:
- Atari-style single-button sticks map naturally (`A` + dpad directions).
- SEGA 3-button maps `B/C` to `B/A` initially (or expose alternate mapping later).
- SEGA 6-button can start in 3-button compatibility mode for phase 1.

## Emulator

Input is only "live" when the framebuffer panel is focused.

- If framebuffer is not focused:
  - latch zeros as controller state, or
  - keep last latched value but block new latches (pick one and document it; recommend latch zeros for deterministic behavior).
- Publish focus in `INPUT_STATUS` so ROM code can reason about paused/unfocused input.

### Implementation

1. **Add input device model**
   - Create `input.h/.cpp` with:
     - host button state (instantaneous),
     - latched state,
     - shift index per port,
     - strobe bit.
2. **Integrate into Bus**
   - Add MMIO decode for `$2008-$200B`.
   - Route writes to strobe logic and reads to shift register outputs.
3. **Integrate into window loop**
   - In `generate_framebuffer_window()`, detect focus via ImGui (`IsWindowFocused`).
   - Poll GLFW keyboard/gamepad and update host button state each frame.
   - Gate updates using framebuffer focus rule.
4. **Controller mapping layer**
   - Keyboard fallback mapping for development.
   - Optional GLFW joystick/gamepad mapping table for SEGA/Atari layouts.
5. **Verification**
   - Unit tests for strobe/latch/shift semantics.
   - Integration ROM test that writes strobe and reads sequence back.
   - Manual check: move focus away from framebuffer and verify zero/no-input reads.

## RTL

- Mirror the same register interface (`$2008-$200B`) in RTL `sys_bus`.
- Synchronize external controller signals to system clock before latching.
- Keep shift/latch behavior identical to emulator to preserve software portability.
