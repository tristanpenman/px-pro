# Plan

My current goal with this project is to implement a basic tile renderer, and respond to input from a Sega-style controller.

## FPGA

- Simple processor, which is capable of addressing block RAM (**in progress**)
  - ~~Find a compatible 6502 core~~
  - ~~Serial debug interface~~
  - Test harness for simulator
    - Add one command to compile and run the RTL tests headlessly in ISim
    - Give each test a cycle limit and return a failing exit code on assertion or timeout
    - Make `tb_t65` assert reset-vector fetches, register results, and RAM writes
    - Test `cpu_core` and `sys_bus` together for read wait states and single-step timing
    - Check debugger bus ownership and RAM and PPU address boundaries
    - Boot the assembled BIOS in simulation and assert `$02FF = $01` and the banner tile IDs
    - Document how to run the suite and rerun one failing test with waveforms
- Simple PPU clone (**in progress**)
  - ~~Wire up VGA signal~~
  - ~~Add CPU-writable tilemap and tile RAM with renderer read ports~~
    - ~~Add block RAM for tilemap ($4018–$4817 - 2KB)~~
    - ~~Add block RAM for tile data ($4818-6817 - 8KB)~~
    - ~~Extend PPU bus decoder to cover $6000–$6817~~
  - Pipeline tile and palette fetches into the line buffers (320×224)
    - Give both RAMs a dedicated renderer read port
    - Fetch the tile ID, pixel index, and RGB444 palette entry
    - Delay line-buffer writes and drain the final pixel at `h = 640`
    - Pre-render row 0, then render one row per VGA line pair
    - Blank VGA rows 448–479
  - Verify BIOS glyph pixels in RTL simulation
    - Check the first `P` on logical row 8 and count 320 writes per row
  - Assert VGA sync widths, RGB blanking, and counter wrap over one frame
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
    - Validate number of cycles required
  - Interrupts
- ~~Bus~~
  - ~~Read / write~~
  - ~~RAM~~
  - ~~Memory mapping~~
- ~~GUI~~
  - ~~Basic window~~
  - ~~Memory inspector~~
  - ~~Step-by-step debugger~~
- ~~Web ROM loading~~
  - ~~Add a browser file input for `.rom` and `.bin` files and trigger it from the Open ROM menu~~
  - ~~Write the selected bytes to Emscripten's virtual filesystem~~
  - ~~Export a C++ entry point that loads the uploaded path through `Bus::load`~~
  - ~~Reset CPU and machine timing after a successful load and show load errors in the status bar~~
  - ~~Enable Open ROM in the web build~~
  - ~~Verify selecting and replacing ROMs, and cancelling the file picker, in a browser~~
  - ~~Publish to GitHub pages~~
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
