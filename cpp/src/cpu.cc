#include "cpu.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include "bus.h"

std::vector<CPU::Instruction> CPU::lookup_{
    // row 0x0
    { "BRK", op<&CPU::BRK>(), addrMode<&CPU::IMM>(), 7 }, // 0x00
    { "ORA", op<&CPU::ORA>(), addrMode<&CPU::IZX>(), 6 }, // 0x01
    { "???", op<&CPU::XXX>(), addrMode<&CPU::IMP>(), 2 }, // 0x02
    { "???", op<&CPU::XXX>(), addrMode<&CPU::IMP>(), 2 }, // 0x03
    { "???", op<&CPU::XXX>(), addrMode<&CPU::IMP>(), 2 }, // 0x04
    { "ORA", op<&CPU::ORA>(), addrMode<&CPU::ZP0>(), 3 }, // 0x05
    { "ASL", op<&CPU::ASL>(), addrMode<&CPU::ZP0>(), 5 }, // 0x06
    { "???", op<&CPU::XXX>(), addrMode<&CPU::IMP>(), 5 }, // 0x07
    {},
    {},
    { "ASL", op<&CPU::ASL>(), addrMode<&CPU::IMP>(), 2 }, // 0x0A
    {},
    {},
    {},
    {},
    {},

    // row 0x1
    { "BPL", op<&CPU::BPL>(), addrMode<&CPU::REL>(), 2 }, // 0x10
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "CLC", op<&CPU::CLC>(), addrMode<&CPU::IMP>(), 2 }, // 0x18
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x2
    { "JSR", op<&CPU::JSR>(), addrMode<&CPU::ABS>(), 6 }, // 0x20
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "AND", op<&CPU::AND>(), addrMode<&CPU::IMM>(), 2 }, // 0x29
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x3
    { "BMI", op<&CPU::BMI>(), addrMode<&CPU::REL>(), 2 }, // 0x30
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "SEC", op<&CPU::SEC>(), addrMode<&CPU::IMP>(), 2 }, // 0x38
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x4
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "EOR", op<&CPU::EOR>(), addrMode<&CPU::IMM>(), 2 }, // 0x49
    {},
    {},
    { "JMP", op<&CPU::JMP>(), addrMode<&CPU::ABS>(), 3 }, // 0x4C
    {},
    {},
    {},

    // row 0x5
    { "BVC", op<&CPU::BVC>(), addrMode<&CPU::REL>(), 2 }, // 0x50
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "CLI", op<&CPU::CLI>(), addrMode<&CPU::IMP>(), 2 }, // 0x58
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x6
    { "RTS", op<&CPU::RTS>(), addrMode<&CPU::IMP>(), 6 }, // 0x60
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::IZX>(), 6 }, // 0x61
    {},
    {},
    {},
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::ZP0>(), 3 }, // 0x65
    {},
    {},
    {},
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::IMM>(), 2 }, // 0x69
    {},
    {},
    { "JMP", op<&CPU::JMP>(), addrMode<&CPU::IND>(), 5 }, // 0x6C
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::ABS>(), 4 }, // 0x6D
    {},
    {},

    // row 0x7
    { "BVS", op<&CPU::BVS>(), addrMode<&CPU::REL>(), 2 }, // 0x70
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::IZY>(), 5 }, // 0x71
    {},
    {},
    {},
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::ZPX>(), 4 }, // 0x75
    {},
    {},
    { "SEI", op<&CPU::SEI>(), addrMode<&CPU::IMP>(), 2 }, // 0x78
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::ABY>(), 4 }, // 0x79
    {},
    {},
    {},
    { "ADC", op<&CPU::ADC>(), addrMode<&CPU::ABX>(), 4 }, // 0x7D
    {},
    {},

    // row 0x8
    {},
    {},
    {},
    {},
    { "STY", op<&CPU::STY>(), addrMode<&CPU::ZP0>(), 3 }, // 0x84
    { "STA", op<&CPU::STA>(), addrMode<&CPU::ZP0>(), 3 }, // 0x85
    { "STX", op<&CPU::STX>(), addrMode<&CPU::ZP0>(), 3 }, // 0x86
    {},
    {},
    {},
    { "TXA", op<&CPU::TXA>(), addrMode<&CPU::IMP>(), 2 }, // 0x8A
    {},
    { "STY", op<&CPU::STY>(), addrMode<&CPU::ABS>(), 4 }, // 0x8C
    { "STA", op<&CPU::STA>(), addrMode<&CPU::ABS>(), 4 }, // 0x8D
    { "STX", op<&CPU::STX>(), addrMode<&CPU::ABS>(), 4 }, // 0x8E
    {},

    // row 0x9
    { "BCC", op<&CPU::BCC>(), addrMode<&CPU::REL>(), 2 }, // 0x90
    { "STA", op<&CPU::STA>(), addrMode<&CPU::IZY>(), 6 }, // 0x91
    {}, // 0x92
    {}, // 0x93
    { "STY", op<&CPU::STY>(), addrMode<&CPU::ZPX>(), 4 }, // 0x94
    {}, // 0x95
    { "STX", op<&CPU::STX>(), addrMode<&CPU::ZPY>(), 4 }, // 0x96
    {}, // 0x97
    { "TYA", op<&CPU::TYA>(), addrMode<&CPU::IMP>(), 2 }, // 0x98
    { "STA", op<&CPU::STA>(), addrMode<&CPU::ABY>(), 5 }, // 0x99
    { "TXS", op<&CPU::TXS>(), addrMode<&CPU::IMP>(), 2 }, // 0x9A
    {},
    {},
    { "STA", op<&CPU::STA>(), addrMode<&CPU::ABX>(), 5 }, // 0x9D
    {},
    {},

    // row 0xA
    { "LDY", op<&CPU::LDY>(), addrMode<&CPU::IMM>(), 2 }, // 0xA0
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::IZX>(), 6 }, // 0xA1
    { "LDX", op<&CPU::LDX>(), addrMode<&CPU::IMM>(), 2 }, // 0xA2
    {}, // 0xA3
    { "LDY", op<&CPU::LDY>(), addrMode<&CPU::ZP0>(), 3 }, // 0xA4
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::ZP0>(), 3 }, // 0xA5
    { "LDX", op<&CPU::LDX>(), addrMode<&CPU::ZP0>(), 3 }, // 0xA6
    {}, // 0xA7
    { "TAY", op<&CPU::TAY>(), addrMode<&CPU::IMP>(), 2 }, // 0xA8
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::IMM>(), 2 }, // 0xA9
    { "TAX", op<&CPU::TAX>(), addrMode<&CPU::IMP>(), 2 }, // 0xAA
    {}, // 0xAB
    { "LDY", op<&CPU::LDY>(), addrMode<&CPU::ABS>(), 4 }, // 0xAC
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::ABS>(), 4 }, // 0xAD
    { "LDX", op<&CPU::LDX>(), addrMode<&CPU::ABS>(), 4 }, // 0xAE
    {}, // 0xAF

    // row 0xB
    { "BCS", op<&CPU::BCS>(), addrMode<&CPU::REL>(), 2 }, // 0xB0
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::IZY>(), 6 }, // 0xB1
    {}, // 0xB2
    {}, // 0xB3
    { "LDY", op<&CPU::LDY>(), addrMode<&CPU::ZPX>(), 4 }, // 0xB4
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::ZPX>(), 4 }, // 0xB5
    { "LDX", op<&CPU::LDX>(), addrMode<&CPU::ZPY>(), 4 }, // 0xB6
    {}, // 0xB7
    { "CLV", op<&CPU::CLV>(), addrMode<&CPU::IMP>(), 2 }, // 0xB8
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::ABY>(), 4 }, // 0xB9
    { "TSX", op<&CPU::TSX>(), addrMode<&CPU::IMP>(), 2 }, // 0xBA
    {}, // 0xBB
    { "LDY", op<&CPU::LDY>(), addrMode<&CPU::ABX>(), 4 }, // 0xBC
    { "LDA", op<&CPU::LDA>(), addrMode<&CPU::ABX>(), 4 }, // 0xBD
    { "LDX", op<&CPU::LDX>(), addrMode<&CPU::ABY>(), 4 }, // 0xBE
    {},

    // row 0xC
    {},
    {},
    {},
    {},
    {},
    {},
    { "DEC", op<&CPU::DEC>(), addrMode<&CPU::ZP0>(), 5 }, // 0xC6
    {},
    { "INY", op<&CPU::INY>(), addrMode<&CPU::IMP>(), 2 }, // 0xC8
    { "CMP", op<&CPU::CMP>(), addrMode<&CPU::IMM>(), 2 }, // 0xC9
    { "DEX", op<&CPU::DEX>(), addrMode<&CPU::IMP>(), 2 }, // 0xCA
    {},
    {},
    {},
    {},
    {},

    // row 0xD
    { "BNE", op<&CPU::BNE>(), addrMode<&CPU::REL>(), 2 }, // 0xD0
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "CLD", op<&CPU::CLD>(), addrMode<&CPU::IMP>(), 2 }, // 0xD8
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0xE
    { "CPX", op<&CPU::CPX>(), addrMode<&CPU::IMM>(), 2 },
    {},
    {},
    {},
    {},
    {},
    { "INC", op<&CPU::INC>(), addrMode<&CPU::ZP0>(), 5 }, // 0xE6
    {},
    { "INX", op<&CPU::INX>(), addrMode<&CPU::IMP>(), 2 }, // 0xE8
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0xF
    { "BEQ", op<&CPU::BEQ>(), addrMode<&CPU::REL>(), 2 },
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "SED", op<&CPU::SED>(), addrMode<&CPU::IMP>(), 2 }, // 0xF8
    {},
    {},
    {},
    {},
    {},
    {},
    {}
};

CPU::CPU(Bus& bus)
    : bus_(bus)
{
}

void CPU::reset()
{
    // get address to set program counter to
    constexpr uint16_t kResetVector = 0xFFFC;

    // program counter (16 bits)
    const uint16_t lo = bus_.read(kResetVector + 0);
    const uint16_t hi = bus_.read(kResetVector + 1);
    pc_ = hi << 8 | lo;

    // reset general registers (8-bit)
    a_ = 0;
    x_ = 0;
    y_ = 0;

    // reset stack pointer (8-bit)
    sp_ = 0xFD;

    // reset status register (8-bit)
    status_ = kUnused;

    // reset cycle count
    cycles_ = 0;
}

void CPU::step()
{
    // check whether there are any cycles remaining on the current instruction
    if (cycles_ == 0) {
        const auto oldPc = pc_;

        // if not, read next opcode...
        opcode_ = bus_.read(pc_++);

        // lookup instruction definition
        if (opcode_ >= lookup_.size()) {
            std::stringstream ss;
            ss << "opcode 0x" << std::hex << static_cast<int>(opcode_) << " out of range";
            throw std::runtime_error(ss.str());
        }

        const auto& instruction = lookup_[opcode_];

        if (!instruction.addrMode.invoke() || !instruction.operate.invoke()) {
            std::stringstream ss;
            ss << "opcode 0x" << std::hex << static_cast<int>(opcode_) << " not implemented";
            throw std::runtime_error(ss.str());
        }

        // how many cycles should this instruction take?
        cycles_ = instruction.cycles;

        // read from memory if necessary
        bool extraCycle = (this->*instruction.addrMode.invoke())();

        // execute instruction
	const bool operationExtraCycle = (this->*instruction.operate.invoke())();
        extraCycle &= operationExtraCycle;

        if (extraCycle) {
            cycles_++;
        }

        if (pc_ == 0) {
            std::cout << "Zero " << oldPc << std::endl;
        }

        setStatusFlag(kUnused, true);
    }

    cycles_--;
}

// Addressing modes
//
// `IMP` - Implicit
// `IMM` - Immediate, <8-bit constant>
// `ZP0` - Zero Page, <8-bit addr>
// `ZPX` - Zero Page X, <8-bit addr + X>
// `ZPY` - Zero Page Y, <8-bit addr + Y>
// `REL` - Relative, <8-bit signed + PC + 2>
// `ABS` - Absolute, <16-bit addr>
// `ABX` - Absolute X, <16-bit addr + X>
// `ABY` - Absolute Y, <16-bit addr + Y>
// `IND` - Indirect <16-bit addr ptr>
// `IZX` - Indexed indirect X, <8-bit table addr + X>
// `IZY` - Indexed indirect Y, <8-bit table addr + Y>

// Implicit, <>
uint8_t CPU::IMP()
{
    fetched_ = a_;
    return 0;
}

// Immediate, <8-bit constant>
uint8_t CPU::IMM()
{
    // next fetch directly from instruction
    addrAbs_ = pc_++;
    return 0;
}

// Zero Page, <8-bit addr>
uint8_t CPU::ZP0()
{
    // read absolute address
    addrAbs_ = bus_.read(pc_++);
    addrAbs_ &= 0x00FF;
    return 0;
}

// Zero Page X, <8-bit addr + X>
uint8_t CPU::ZPX()
{
    // read absolute address, add x offset
    addrAbs_ = bus_.read(pc_++) + x_;
    addrAbs_ &= 0x00FF;
    return 0;
}

// Zero Page Y, <8-bit addr + Y>
uint8_t CPU::ZPY()
{
    // read absolute address, add y offset
    addrAbs_ = bus_.read(pc_++) + y_;
    addrAbs_ &= 0x00FF;
    return 0;
}

// Relative, <8-bit signed + PC + 2>
uint8_t CPU::REL()
{
    // read relative address
    const auto addr = bus_.read(pc_++);
    // extend to 16-bit two's complement
    addrRel_ = addr & 0x80 ? addr | 0xFF00 : addr;
    return 0;
}

// Absolute, <16-bit addr>
uint8_t CPU::ABS()
{
    // read 16-bit addr
    const auto lo = bus_.read(pc_++);
    const auto hi = bus_.read(pc_++);
    addrAbs_ = hi << 8 | lo;
    return 0;
}

// Absolute X, <16-bit addr + X>
uint8_t CPU::ABX()
{
    // read 16-bit addr
    const auto lo = bus_.read(pc_++);
    const auto hi = bus_.read(pc_++);
    addrAbs_ = hi << 8 | lo;
    addrAbs_ += x_;

    // change of page requires an additional cycle
    if ((addrAbs_ & 0xFF00) != hi << 8) {
        return 1;
    }

    return 0;
}

// Absolute Y, <16-bit addr + Y>
uint8_t CPU::ABY()
{
    // read 16-bit addr
    const auto lo = bus_.read(pc_++);
    const auto hi = bus_.read(pc_++);
    addrAbs_ = hi << 8 | lo;
    addrAbs_ += y_;

    // change of page requires an additional cycle
    if ((addrAbs_ & 0xFF00) != hi << 8) {
        return 1;
    }

    return 0;
}

// Indirect <16-bit addr ptr>
uint8_t CPU::IND()
{
    // read 16-bit ptr
    const auto lo = bus_.read(pc_++);
    const auto hi = bus_.read(pc_++);
    const auto ptr = hi << 8 | lo;

    if (lo == 0x00FF) {
        // Simulate page boundary hardware bug
        addrAbs_ = bus_.read(ptr & 0x00FF) << 8 | bus_.read(ptr);
    } else {
        // Normal behavior
        addrAbs_ = bus_.read(ptr + 1) << 8 | bus_.read(ptr);
    }

    return 0;
}

// Indexed indirect X, <8-bit table addr + X>
uint8_t CPU::IZX()
{
    const uint16_t base = bus_.read(pc_++);
    const uint16_t lo = bus_.read(static_cast<uint16_t>(base + static_cast<uint16_t>(x_)) & 0x00FF);
    const uint16_t hi = bus_.read(static_cast<uint16_t>(base + static_cast<uint16_t>(x_) + 1) & 0x00FF);

    addrAbs_ = hi << 8 | lo;

    return 0;
}

// Indexed indirect Y, <8-bit table addr> + Y
uint8_t CPU::IZY()
{
    const uint16_t base = bus_.read(pc_++);

    const auto lo = bus_.read(base & 0x00FF);
    const auto hi = bus_.read((base + 1) & 0x00FF);

    addrAbs_ = hi << 8 | lo;
    addrAbs_ += y_;

    // change of page requires an additional cycle
    if ((addrAbs_ & 0xFF00) != hi << 8) {
        return 1;
    }

    return 0;
}

// Instructions
//
// See https://www.masswerk.at/6502/6502_instruction_set.html for details

uint8_t CPU::ADC()
{
    const uint8_t fetched = fetch();
    const uint16_t temp = static_cast<uint16_t>(a_) + fetched + (status_ & kCarry ? 1 : 0);
    const uint8_t result = temp & 0x00FF;

    setStatusFlag(kCarry, temp > 0x00FF);
    setStatusFlag(kZero, result == 0x00);
    setStatusFlag(kOverflow, (~(a_ ^ fetched) & (a_ ^ result) & 0x80) != 0);
    setStatusFlag(kNegative, result & 0x80);

    a_ = result;

    return 1;
}

uint8_t CPU::AND()
{
    a_ &= fetch();

    setStatusFlag(kZero, a_ == 0);
    setStatusFlag(kNegative, a_ & 0x80); // high bit set = negative

    return 0;
}

uint8_t CPU::ASL()
{
    const uint16_t temp = static_cast<uint16_t>(fetch()) << 1;

    setStatusFlag(kCarry, (temp & 0xFF00) != 0x0000);
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);

    if (lookup_[opcode_].addrMode.invoke() == &CPU::IMP) {
        a_ = temp & 0x00FF;
    } else {
        bus_.write(addrAbs_, temp & 0x00FF);
    }

    return 0;
}

uint8_t CPU::branchIf(const bool condition)
{
    if (!condition) {
        return 0;
    }

    const auto target = static_cast<uint16_t>(pc_ + addrRel_);
    ++cycles_;
    if ((target & 0xFF00) != (pc_ & 0xFF00)) {
        ++cycles_;
    }
    pc_ = target;
    return 0;
}

uint8_t CPU::BCC()
{
    return branchIf((status_ & kCarry) == 0);
}

uint8_t CPU::BCS()
{
    return branchIf((status_ & kCarry) != 0);
}

uint8_t CPU::BEQ()
{
    return branchIf((status_ & kZero) != 0);
}

uint8_t CPU::BMI()
{
    return branchIf((status_ & kNegative) != 0);
}

uint8_t CPU::BNE()
{
    return branchIf((status_ & kZero) == 0);
}

uint8_t CPU::BPL()
{
    return branchIf((status_ & kNegative) == 0);
}

uint8_t CPU::BRK()
{
    // write return value to stack
    bus_.write(0x0100 | sp_, pc_ >> 8);
    sp_--;
    bus_.write(0x0100 | sp_, pc_ & 0x00FF);
    sp_--;

    // write status to stack, with break set
    bus_.write(0x0100 | sp_, status_ | kBreak | kUnused);
    sp_--;

    setStatusFlag(kBreak, true);

    // program counter (16 bits)
    const uint16_t lo = bus_.read(0xFFFE);
    const uint16_t hi = bus_.read(0xFFFF);
    pc_ = hi << 8 | lo;

    return 0;
}

uint8_t CPU::BVC()
{
    return branchIf((status_ & kOverflow) == 0);
}

uint8_t CPU::BVS()
{
    return branchIf((status_ & kOverflow) != 0);
}

uint8_t CPU::CLC()
{
    setStatusFlag(kCarry, false);
    return 0;
}

uint8_t CPU::CLD()
{
    setStatusFlag(kDecimal, false);
    return 0;
}

uint8_t CPU::CLI()
{
    setStatusFlag(kInterruptDisable, false);
    return 0;
}

uint8_t CPU::CLV()
{
    setStatusFlag(kOverflow, false);
    return 0;
}

uint8_t CPU::CMP()
{
    const auto fetched = fetch();
    const uint16_t temp = static_cast<uint16_t>(a_) - static_cast<uint16_t>(fetched);
    // update status
    setStatusFlag(kCarry, a_ >= fetched);
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::CPX()
{
    const auto fetched = fetch();
    const uint16_t temp = static_cast<uint16_t>(x_) - static_cast<uint16_t>(fetched);
    // update status
    setStatusFlag(kCarry, x_ >= fetched);
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::DEC()
{
    const auto fetched = fetch();
    const uint8_t temp = fetched - 1;
    bus_.write(addrAbs_, temp);
    setStatusFlag(kZero, temp == 0x00);
    setStatusFlag(kNegative, temp & 0x80);
    return 0;
}

uint8_t CPU::DEX()
{
    x_--;
    setStatusFlag(kZero, x_ == 0x00);
    setStatusFlag(kNegative, x_ & 0x80);
    return 0;
}

uint8_t CPU::EOR()
{
    const auto fetched = fetch();
    a_ ^= fetched;
    setStatusFlag(kZero, a_ == 0x00);
    setStatusFlag(kNegative, a_ & 0x80);
    return 0;
}

uint8_t CPU::INC()
{
    // increment memory location
    const auto fetched = fetch();
    const uint16_t temp = fetched + 1;
    bus_.write(addrAbs_, temp & 0x00FF);
    // update status
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);
    return 0;
}

uint8_t CPU::INY()
{
    y_++;
    setStatusFlag(kZero, y_ == 0x00);
    setStatusFlag(kNegative, y_ & 0x80);
    return 0;
}

uint8_t CPU::INX()
{
    x_++;
    setStatusFlag(kZero, x_ == 0x00);
    setStatusFlag(kNegative, x_ & 0x80);
    return 0;
}

uint8_t CPU::JMP()
{
    pc_ = addrAbs_;
    return 0;
}

// Jump to New Location Saving Return Address
uint8_t CPU::JSR()
{
    // previous address
    const uint16_t prevPc = pc_ - 1;

    bus_.write(0x0100 | sp_, prevPc >> 8);
    sp_--;
    bus_.write(0x0100 | sp_, prevPc & 0x00FF);
    sp_--;

    pc_ = addrAbs_;
    return 0;
}

uint8_t CPU::LDA()
{
    a_ = fetch();
    setStatusFlag(kZero, a_ == 0);
    setStatusFlag(kNegative, a_ & 0x80); // high bit set = negative
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::LDX()
{
    x_ = fetch();
    setStatusFlag(kZero, x_ == 0);
    setStatusFlag(kNegative, x_ & 0x80); // high bit set = negative
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::LDY()
{
    y_ = fetch();
    setStatusFlag(kZero, y_ == 0);
    setStatusFlag(kNegative, y_ & 0x80); // high bit set = negative
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::ORA()
{
    a_ |= fetch();

    setStatusFlag(kZero, a_ == 0);
    setStatusFlag(kNegative, a_ & 0x80); // high bit set = negative

    return 0;
}

uint8_t CPU::RTS()
{
    sp_++;
    pc_ = static_cast<uint16_t>(bus_.read(0x0100 + sp_));
    sp_++;
    pc_ |= static_cast<uint16_t>(bus_.read(0x0100 + sp_)) << 8;
    pc_++;

    return 0;
}

uint8_t CPU::SEC()
{
    setStatusFlag(kCarry, true);
    return 0;
}

uint8_t CPU::SED()
{
    setStatusFlag(kDecimal, true);
    return 0;
}

uint8_t CPU::SEI()
{
    setStatusFlag(kInterruptDisable, true);
    return 0;
}

uint8_t CPU::STA()
{
    bus_.write(addrAbs_, a_);
    return 0;
}

uint8_t CPU::STX()
{
    bus_.write(addrAbs_, x_);
    return 0;
}

uint8_t CPU::STY()
{
    bus_.write(addrAbs_, y_);
    return 0;
}

uint8_t CPU::TAX()
{
    x_ = a_;

    setStatusFlag(kZero, x_ == 0);
    setStatusFlag(kNegative, x_ & 0x80); // high bit set = negative

    return 0;
}

uint8_t CPU::TAY()
{
    y_ = a_;

    setStatusFlag(kZero, y_ == 0);
    setStatusFlag(kNegative, y_ & 0x80);

    return 0;
}

uint8_t CPU::TSX()
{
    x_ = sp_;

    setStatusFlag(kZero, x_ == 0);
    setStatusFlag(kNegative, x_ & 0x80);

    return 0;
}

uint8_t CPU::TXA()
{
    a_ = x_;

    setStatusFlag(kZero, a_ == 0);
    setStatusFlag(kNegative, a_ & 0x80);

    return 0;
}

uint8_t CPU::TXS()
{
    setRegSP(x_);
    return 0;
}

uint8_t CPU::TYA()
{
    a_ = y_;

    setStatusFlag(kZero, a_ == 0);
    setStatusFlag(kNegative, a_ & 0x80);

    return 0;
}

uint8_t CPU::XXX()
{
    return 0;
}

uint8_t CPU::fetch()
{
    if (lookup_[opcode_].addrMode.invoke() != &CPU::IMP) {
        fetched_ = bus_.read(addrAbs_);
    }

    return fetched_;
}
