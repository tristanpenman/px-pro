# Plan

## FPGA

- Simple processor, which is capable of addressing block RAM (**in progress**)
  - ~~Find a compatible 6502 core~~
  - ~~Serial debug interface~~
  - Test harness for simulator
- Simple PPU clone (**in progress**)
  - ~~Wire up VGA signal~~
  - Develop and test independently
    - Controlled via serial/UART interface
    - Write directly to registers
- SDRAM controller
  - Make available to CPU via bus
  - Paging to access larger regions of memory
- BIOS/OS
  - Develop on emulator
- Input
  - PS/2 Keyboard
  - SEGA controller
  - Interrupt driven (?)
- Audio
  - Basic audio synth

## Emulator

- CPU based on NMOS 6502 (**in progress**)
  - ~~Understand basic functionality~~
    - ~~Registers~~
    - ~~Cycle Counter~~
    - ~~Status Flags~~
  - ~~What happens when reset is triggered?~~
    - ~~Initial state~~
      - ~~Program counter~~
      - ~~Status flags~~
  - ~~Helpers for addressing modes~~
  - OpCode table
    - Instruction handlers (**in progress**)
    - Number of cycles required
  - Interrupts
- ~~Bus~~
  - ~~Read / write~~
  - ~~RAM~~
  - ~~Memory mapping~~
- ~~GUI~~
  - ~~Basic window~~
  - ~~Memory inspector~~
  - ~~Step-by-step debugger~~
- Tests
  - Basic file IO to read rom into memory
  - Simple programs
- Input (NES-style MMIO)
  - Add INPUT_STROBE + INPUT_PORT registers on bus
  - Latch/shift button serialization compatible with NES polling flow
  - Map SEGA/Atari physical inputs onto canonical 8-bit logical controller state
  - Gate input processing on framebuffer focus
  - Add emulator tests for strobe/latch/shift + focus gating
- PPU (Custom)
  - TBD
