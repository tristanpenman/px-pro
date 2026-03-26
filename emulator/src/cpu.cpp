#include <iostream>
#include <stdexcept>
#include <sstream>
#include <utility>

#include "bus.h"
#include "cpu.h"

std::vector<CPU::Instruction> CPU::s_lookup{
    // row 0x0
    { "BRK", Op<&CPU::BRK>(), AddrMode<&CPU::IMM>(), 7 }, // 0x00
    { "ORA", Op<&CPU::ORA>(), AddrMode<&CPU::IZX>(), 6 }, // 0x01
    { "???", Op<&CPU::XXX>(), AddrMode<&CPU::IMP>(), 2 }, // 0x02
    { "???", Op<&CPU::XXX>(), AddrMode<&CPU::IMP>(), 2 }, // 0x03
    { "???", Op<&CPU::XXX>(), AddrMode<&CPU::IMP>(), 2 }, // 0x04
    { "ORA", Op<&CPU::ORA>(), AddrMode<&CPU::ZP0>(), 3 }, // 0x05
    { "ASL", Op<&CPU::ASL>(), AddrMode<&CPU::ZP0>(), 5 }, // 0x06
    { "???", Op<&CPU::XXX>(), AddrMode<&CPU::IMP>(), 5 }, // 0x07
    {},
    {},
    { "ASL", Op<&CPU::ASL>(), AddrMode<&CPU::IMP>(), 2 }, // 0x0A
    {},
    {},
    {},
    {},
    {},

    // row 0x1
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "CLC", Op<&CPU::CLC>(), AddrMode<&CPU::IMP>(), 2 }, // 0x18
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x2
    { "JSR", Op<&CPU::JSR>(), AddrMode<&CPU::ABS>(), 6 }, // 0x20
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "AND", Op<&CPU::AND>(), AddrMode<&CPU::IMM>(), 2 }, // 0x29
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x3
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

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
    { "EOR", Op<&CPU::EOR>(), AddrMode<&CPU::IMM>(), 2 }, // 0x49
    {},
    {},
    { "JMP", Op<&CPU::JMP>(), AddrMode<&CPU::ABS>(), 3 }, // 0x4C
    {},
    {},
    {},

    // row 0x5
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x6
    { "RTS", Op<&CPU::RTS>(), AddrMode<&CPU::IMP>(), 6 }, // 0x60
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "JMP", Op<&CPU::JMP>(), AddrMode<&CPU::IND>(), 5 }, // 0x6C
    {},
    {},
    {},

    // row 0x7
    { "BVS", Op<&CPU::BVS>(), AddrMode<&CPU::REL>(), 2 /**/ }, // 0x70
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "SEI", Op<&CPU::SEI>(), AddrMode<&CPU::IMP>(), 2 }, // 0x78
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x8
    {},
    {},
    {},
    {},
    {},
    { "STA", Op<&CPU::STA>(), AddrMode<&CPU::ZP0>(), 3 }, // 0x85
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "STA", Op<&CPU::STA>(), AddrMode<&CPU::ABS>(), 4 }, // 0x8D
    {},
    {},

    // row 0x9
    {},
    { "STA", Op<&CPU::STA>(), AddrMode<&CPU::IZY>(), 6 }, // 0x91
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "STA", Op<&CPU::STA>(), AddrMode<&CPU::ABY>(), 5 }, // 0x99
    { "TXS", Op<&CPU::TXS>(), AddrMode<&CPU::IMP>(), 2 }, // 0x9A
    {},
    {},
    { "STA", Op<&CPU::STA>(), AddrMode<&CPU::ABX>(), 5 }, // 0x9D
    {},
    {},

    // row 0xA
    { "LDY", Op<&CPU::LDY>(), AddrMode<&CPU::IMM>(), 2 }, // 0xA0
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::IZX>(), 6 }, // 0xA1
    { "LDX", Op<&CPU::LDX>(), AddrMode<&CPU::IMM>(), 2 }, // 0xA2
    {}, // 0xA3
    { "LDY", Op<&CPU::LDY>(), AddrMode<&CPU::ZP0>(), 3 }, // 0xA4
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::ZP0>(), 3 }, // 0xA5
    { "LDX", Op<&CPU::LDX>(), AddrMode<&CPU::ZP0>(), 3 }, // 0xA6
    {}, // 0xA7
    {}, // 0xA8
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::IMM>(), 2 }, // 0xA9
    { "TAX", Op<&CPU::TAX>(), AddrMode<&CPU::IMP>(), 2 }, // 0xAA
    {}, // 0xAB
    { "LDY", Op<&CPU::LDY>(), AddrMode<&CPU::ABS>(), 4 }, // 0xAC
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::ABS>(), 4 }, // 0xAD
    { "LDX", Op<&CPU::LDX>(), AddrMode<&CPU::ABS>(), 4 }, // 0xAE
    {}, // 0xAF

    // row 0xB
    {}, // 0xB0
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::IZY>(), 6 }, // 0xB1
    {}, // 0xB2
    {}, // 0xB3
    { "LDY", Op<&CPU::LDY>(), AddrMode<&CPU::ZPX>(), 4 }, // 0xB4
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::ZPX>(), 4 }, // 0xB5
    { "LDX", Op<&CPU::LDX>(), AddrMode<&CPU::ZPY>(), 4 }, // 0xB6
    {}, // 0xB7
    {}, // 0xB8
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::ABY>(), 4 }, // 0xB9
    {}, // 0xBA
    {}, // 0xBB
    { "LDY", Op<&CPU::LDY>(), AddrMode<&CPU::ABX>(), 4 }, // 0xBC
    { "LDA", Op<&CPU::LDA>(), AddrMode<&CPU::ABX>(), 4 }, // 0xBD
    { "LDX", Op<&CPU::LDX>(), AddrMode<&CPU::ABY>(), 4 }, // 0xBE
    {},

    // row 0xC
    {},
    {},
    {},
    {},
    {},
    {},
    { "DEC", Op<&CPU::DEC>(), AddrMode<&CPU::ZP0>(), 5 }, // 0xC6
    {},
    { "INY", Op<&CPU::INY>(), AddrMode<&CPU::IMP>(), 2 }, // 0xC8
    { "CMP", Op<&CPU::CMP>(), AddrMode<&CPU::IMM>(), 2 }, // 0xC9
    { "DEX", Op<&CPU::DEX>(), AddrMode<&CPU::IMP>(), 2 }, // 0xCA
    {},
    {},
    {},
    {},
    {},

    // row 0xD
    { "BNE", Op<&CPU::BNE>(), AddrMode<&CPU::REL>(), 2 }, // 0xD0
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "CLD", Op<&CPU::CLD>(), AddrMode<&CPU::IMP>(), 2 }, // 0xD8
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0xE
    { "CPX", Op<&CPU::CPX>(), AddrMode<&CPU::IMM>(), 2 },
    {},
    {},
    {},
    {},
    {},
    { "INC", Op<&CPU::INC>(), AddrMode<&CPU::ZP0>(), 5 }, // 0xE6
    {},
    { "INX", Op<&CPU::INX>(), AddrMode<&CPU::IMP>(), 2 }, // 0xE8
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0xF
    { "BEQ", Op<&CPU::BEQ>(), AddrMode<&CPU::REL>(), 2 },
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {}
};

CPU::CPU(std::shared_ptr<Bus> bus)
  : m_bus(std::move(bus))
{
}

void CPU::reset()
{
    // get address to set program counter to
    constexpr uint16_t addr_reset = 0xFFFC;

    // program counter (16 bits)
    const uint16_t lo = m_bus->read(addr_reset + 0);
    const uint16_t hi = m_bus->read(addr_reset + 1);
    m_pc = hi << 8 | lo;

    // reset general registers (8-bit)
    m_a = 0;
    m_x = 0;
    m_y = 0;

    // reset stack pointer (8-bit)
    m_sp = 0xFD;

    // reset status register (8-bit)
    m_status = kUnused;

    // reset cycle count
    m_cycles = 0;
}

void CPU::step()
{
    // check whether there are any cycles remaining on the current instruction
    if (m_cycles == 0) {
        const auto old_pc = m_pc;

        // if not, read next opcode...
        m_opcode = m_bus->read(m_pc++);

        // lookup instruction definition
        if (m_opcode >= s_lookup.size()) {
            std::stringstream ss;
            ss << "opcode 0x" << std::hex << static_cast<int>(m_opcode) << " out of range";
            throw std::runtime_error(ss.str());
        }

        const auto &instruction = s_lookup[m_opcode];

        if (!instruction.addr_mode.invoke() || !instruction.operate.invoke()) {
            std::stringstream ss;
            ss << "opcode 0x" << std::hex << static_cast<int>(m_opcode) << " not implemented";
            throw std::runtime_error(ss.str());
        }

        // how many cycles should this instruction take?
        m_cycles = instruction.cycles;

        // read from memory if necessary
        bool extraCycle = (this->*instruction.addr_mode.invoke())();

        // execute instruction
        extraCycle &= (this->*instruction.operate.invoke())();

        if (extraCycle) {
            m_cycles++;
        }

        if (m_pc == 0) {
            std::cout << "Zero " << old_pc << std::endl;
        }

        setStatusFlag(kUnused, true);
    }

    m_cycles--;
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
    m_fetched = m_a;
    return 0;
}

// Immediate, <8-bit constant>
uint8_t CPU::IMM()
{
    // next fetch directly from instruction
    m_addr_abs = m_pc++;
    return 0;
}

// Zero Page, <8-bit addr>
uint8_t CPU::ZP0()
{
    // read absolute address
    m_addr_abs = m_bus->read(m_pc++);
    m_addr_abs &= 0x00FF;
    return 0;
}

// Zero Page X, <8-bit addr + X>
uint8_t CPU::ZPX()
{
    // read absolute address, add x offset
    m_addr_abs = m_bus->read(m_pc++) + m_x;
    m_addr_abs &= 0x00FF;
    return 0;
}

// Zero Page Y, <8-bit addr + Y>
uint8_t CPU::ZPY()
{
    // read absolute address, add y offset
    m_addr_abs = m_bus->read(m_pc++) + m_y;
    m_addr_abs &= 0x00FF;
    return 0;
}

// Relative, <8-bit signed + PC + 2>
uint8_t CPU::REL()
{
    // read relative address
    const auto addr = m_bus->read(m_pc++);
    // extend to 16-bit two's complement
    m_addr_rel = addr & 0x80 ? addr | 0xFF00 : addr;
    return 0;
}

// Absolute, <16-bit addr>
uint8_t CPU::ABS()
{
    // read 16-bit addr
    const auto lo = m_bus->read(m_pc++);
    const auto hi = m_bus->read(m_pc++);
    m_addr_abs = hi << 8 | lo;
    return 0;
}

// Absolute X, <16-bit addr + X>
uint8_t CPU::ABX()
{
    // read 16-bit addr
    const auto lo = m_bus->read(m_pc++);
    const auto hi = m_bus->read(m_pc++);
    m_addr_abs = hi << 8 | lo;
    m_addr_abs += m_x;

    // change of page requires an additional cycle
    if ((m_addr_abs & 0xFF00) != hi << 8) {
        return 1;
    }

    return 0;
}

// Absolute Y, <16-bit addr + Y>
uint8_t CPU::ABY()
{
    // read 16-bit addr
    const auto lo = m_bus->read(m_pc++);
    const auto hi = m_bus->read(m_pc++);
    m_addr_abs = hi << 8 | lo;
    m_addr_abs += m_y;

    // change of page requires an additional cycle
    if ((m_addr_abs & 0xFF00) != hi << 8) {
        return 1;
    }

    return 0;
}

// Indirect <16-bit addr ptr>
uint8_t CPU::IND()
{
    // read 16-bit ptr
    const auto lo = m_bus->read(m_pc++);
    const auto hi = m_bus->read(m_pc++);
    const auto ptr = hi << 8 | lo;

    if (lo == 0x00FF) {
        // Simulate page boundary hardware bug
        m_addr_abs = m_bus->read(ptr & 0x00FF) << 8 | m_bus->read(ptr);
    } else {
        // Normal behavior
        m_addr_abs = m_bus->read(ptr + 1) << 8 | m_bus->read(ptr);
    }

    return 0;
}

// Indexed indirect X, <8-bit table addr + X>
uint8_t CPU::IZX()
{
    const uint16_t base = m_bus->read(m_pc++);
    const uint16_t lo = m_bus->read(static_cast<uint16_t>(base + static_cast<uint16_t>(m_x)) & 0x00FF);
    const uint16_t hi = m_bus->read(static_cast<uint16_t>(base + static_cast<uint16_t>(m_x) + 1) & 0x00FF);

    m_addr_abs = hi << 8 | lo;

    return 0;
}

// Indexed indirect Y, <8-bit table addr> + Y
uint8_t CPU::IZY()
{
    const uint16_t base = m_bus->read(m_pc++);

    const auto lo = m_bus->read(base & 0x00FF);
    const auto hi = m_bus->read((base + 1) & 0x00FF);

    m_addr_abs = hi << 8 | lo;
    m_addr_abs += m_y;

    // change of page requires an additional cycle
    if ((m_addr_abs & 0xFF00) != hi << 8) {
        return 1;
    }

    return 0;
}

// Instructions
//
// See https://www.masswerk.at/6502/6502_instruction_set.html for details

uint8_t CPU::AND()
{
    m_a &= fetch();

    setStatusFlag(kZero, m_a == 0);
    setStatusFlag(kNegative, m_a & 0x80); // high bit set = negative

    return 0;
}

uint8_t CPU::ASL()
{
    const uint16_t temp = static_cast<uint16_t>(fetch()) << 1;

    setStatusFlag(kCarry, (temp & 0xFF00) != 0x0000);
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);

    if (s_lookup[m_opcode].addr_mode.invoke() == &CPU::IMP) {
        m_a = temp & 0x00FF;
    } else {
        m_bus->write(m_addr_abs, temp & 0x00FF);
    }

    return 0;
}

uint8_t CPU::BEQ()
{
    if (m_status & kZero) {
        m_cycles++;
        m_addr_abs = m_pc + m_addr_rel;

        // check for page change
        if ((m_addr_abs & 0xFF00) != (m_pc & 0xFF00)) {
            m_cycles++;
        }

        // new pc
        m_pc = m_addr_abs;
    }

    return 0;
}

uint8_t CPU::BNE()
{
    if (!(m_status & kZero)) {
        m_cycles++;
        m_addr_abs = m_pc + m_addr_rel;

        // check for page change
        if ((m_addr_abs & 0xFF00) != (m_pc & 0xFF00)) {
            m_cycles++;
        }

        // new pc
        m_pc = m_addr_abs;
    }

    return 0;
}

uint8_t CPU::BRK()
{
    // write return value to stack
    m_bus->write(0x0100 | m_sp, m_pc >> 8);
    m_sp--;
    m_bus->write(0x0100 | m_sp, m_pc & 0x00FF);
    m_sp--;

    // write status to stack, with break set
    m_bus->write(0x0100 | m_sp, m_status | kBreak | kUnused);
    m_sp--;

    setStatusFlag(kBreak, true);

    // program counter (16 bits)
    const uint16_t lo = m_bus->read(0xFFFE);
    const uint16_t hi = m_bus->read(0xFFFF);
    m_pc = hi << 8 | lo;

    return 0;
}

uint8_t CPU::BVS()
{
    if (m_status & kOverflow) {
        m_cycles++;
        m_addr_abs = m_pc + m_addr_rel;

        // check for page change
        if ((m_addr_abs & 0xFF00) != (m_pc & 0xFF00)) {
            m_cycles++;
        }

        // new pc
        m_pc = m_addr_abs;
    }

    return 0;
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

uint8_t CPU::CMP()
{
    const auto fetched = fetch();
    const uint16_t temp = static_cast<uint16_t>(m_a) - static_cast<uint16_t>(fetched);
    // update status
    setStatusFlag(kCarry, m_a >= fetched);
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::CPX()
{
    const auto fetched = fetch();
    const uint16_t temp = static_cast<uint16_t>(m_x) - static_cast<uint16_t>(fetched);
    // update status
    setStatusFlag(kCarry, m_x >= fetched);
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::DEC()
{
    const auto fetched = fetch();
    const uint8_t temp = fetched - 1;
    m_bus->write(m_addr_abs, temp);
    setStatusFlag(kZero, temp == 0x00);
    setStatusFlag(kNegative, temp & 0x80);
    return 0;
}

uint8_t CPU::DEX()
{
    m_x--;
    setStatusFlag(kZero, m_x == 0x00);
    setStatusFlag(kNegative, m_x & 0x80);
    return 0;
}

uint8_t CPU::EOR()
{
    const auto fetched = fetch();
    m_a ^= fetched;
    setStatusFlag(kZero, m_a == 0x00);
    setStatusFlag(kNegative, m_a & 0x80);
    return 0;
}

uint8_t CPU::INC()
{
    // increment memory location
    const auto fetched = fetch();
    const uint16_t temp = fetched + 1;
    m_bus->write(m_addr_abs, temp & 0x00FF);
    // update status
    setStatusFlag(kZero, (temp & 0x00FF) == 0x0000);
    setStatusFlag(kNegative, temp & 0x0080);
    return 0;
}

uint8_t CPU::INY()
{
    m_y++;
    setStatusFlag(kZero, m_y == 0x00);
    setStatusFlag(kNegative, m_y & 0x80);
    return 0;
}

uint8_t CPU::INX()
{
    m_x++;
    setStatusFlag(kZero, m_x == 0x00);
    setStatusFlag(kNegative, m_x & 0x80);
    return 0;
}

uint8_t CPU::JMP()
{
    m_pc = m_addr_abs;
    return 0;
}

// Jump to New Location Saving Return Address
uint8_t CPU::JSR()
{
    // previous address
    const uint16_t prev_pc = m_pc - 1;

    m_bus->write(0x0100 | m_sp, prev_pc >> 8);
    m_sp--;
    m_bus->write(0x0100 | m_sp, prev_pc & 0x00FF);
    m_sp--;

    m_pc = m_addr_abs;
    return 0;
}

uint8_t CPU::LDA()
{
    m_a = fetch();
    setStatusFlag(kZero, m_a == 0);
    setStatusFlag(kNegative, m_a & 0x80); // high bit set = negative
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::LDX()
{
    m_x = fetch();
    setStatusFlag(kZero, m_x == 0);
    setStatusFlag(kNegative, m_x & 0x80); // high bit set = negative
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::LDY()
{
    m_y = fetch();
    setStatusFlag(kZero, m_y == 0);
    setStatusFlag(kNegative, m_y & 0x80); // high bit set = negative
    // fetch adds one cycle
    return 1;
}

uint8_t CPU::ORA()
{
    m_a |= fetch();

    setStatusFlag(kZero, m_a == 0);
    setStatusFlag(kNegative, m_a & 0x80); // high bit set = negative

    return 0;
}

uint8_t CPU::RTS()
{
    m_sp++;
    m_pc = static_cast<uint16_t>(m_bus->read(0x0100 + m_sp));
    m_sp++;
    m_pc |= static_cast<uint16_t>(m_bus->read(0x0100 + m_sp)) << 8;
    m_pc++;

    return 0;
}

uint8_t CPU::SEI()
{
    setStatusFlag(kInterruptDisable, true);
    return 0;
}

uint8_t CPU::STA()
{
    m_bus->write(m_addr_abs, m_a);
    return 0;
}

uint8_t CPU::TAX()
{
    m_x = m_a;

    setStatusFlag(kZero, m_x == 0);
    setStatusFlag(kNegative, m_x & 0x80); // high bit set = negative

    return 0;
}

uint8_t CPU::TXS()
{
    setRegSP(m_x);
    return 0;
}

uint8_t CPU::XXX()
{
    return 0;
}

uint8_t CPU::fetch()
{
    if (s_lookup[m_opcode].addr_mode.invoke() != &CPU::IMP) {
        m_fetched = m_bus->read(m_addr_abs);
    }

    return m_fetched;
}
