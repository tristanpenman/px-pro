# Instructions

This is the list of currently unsupported 6502 instructions in the PX Pro emulator.

This list reflects instructions declared in `cpp/src/cpu.h` but not implemented in `cpp/src/cpu.cpp`.

- ADC - Add with Carry
- BCC - Branch if Carry Clear
- BCS - Branch if Carry Set
- BIT - Bit Test
- BMI - Branch if Minus
- BPL - Branch if Positive
- BVC - Branch if Overflow Clear
- CLI - Clear Interrupt Disable
- CLV - Clear Overflow Flag
- CPY - Compare Y Register
- DEY - Decrement Y Register
- LSR - Logical Shift Right
- NOP - No Operation
- PHA - Push Accumulator
- PHP - Push Processor Status
- PLA - Pull Accumulator
- PLP - Pull Processor Status
- ROL - Rotate Left
- ROR - Rotate Right
- RTI - Return from Interrupt
- SBC - Subtract with Carry
- SEC - Set Carry Flag
- SED - Set Decimal Flag
- STX - Store X Register
- STY - Store Y Register
- TAY - Transfer Accumulator to Y
- TSX - Transfer Stack Pointer to X
- TXA - Transfer X to Accumulator
- TYA - Transfer Y to Accumulator
