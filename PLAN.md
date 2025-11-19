# Plan

## FPGA

- Simple processor, which is capable of addressing block RAM
  - Find a compatible 6502 core
  - Test harness for simulator
  - Serial debug interface
- Simple PPU clone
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

- CPU (NMOS 6502)
  - Registers
  - Cycle Counter
  - Status Flags
  - What happens when reset is triggered?
    - Initial state
      - Program counter
      - Status flags
  - Helpers for addressing modes
  - OpCode table
    - Instruction handlers
    - Number of cycles required
  - Interrupts
- Bus
  - Read / write
  - RAM
  - Memory mapping
- Tests
  - Basic file IO to read rom into memory
  - Simple programs
- GUI (Qt)
  - Basic window
  - Memory inspector
  - Step-by-step debugger
- PPU (Custom)
  - TBD
- Boot ROM
  - Code up simple test ROM in ASM
