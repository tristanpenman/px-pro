#include <iostream>
#include <stdexcept>

#include "bus.h"
#include "cpu.h"

std::vector<CPU::Instruction> CPU::s_lookup{
    // row 0x0
    { "BRK", &CPU::BRK, &CPU::IMM, 7 }, // 0x00
    { "ORA", &CPU::ORA, &CPU::IZX, 6 }, // 0x01
    { "???", &CPU::XXX, &CPU::IMP, 2 }, // 0x02
    { "???", &CPU::XXX, &CPU::IMP, 2 }, // 0x03
    { "???", &CPU::XXX, &CPU::IMP, 2 }, // 0x04
    { "ORA", &CPU::ORA, &CPU::ZP0, 3 }, // 0x05
    { "ASL", &CPU::ASL, &CPU::IMP, 5 }, // 0x06
    { "???", &CPU::XXX, &CPU::IMP, 5 }, // 0x07
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x1
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x2
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x3
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x4
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x5
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x6
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x7
    { "BVS", &CPU::BVS, &CPU::REL, 2 /**/ }, // 0x70
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "SEI", &CPU::SEI, &CPU::IMP, 2 }, // 0x78
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0x8
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0x9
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
    { "TXS", &CPU::TXS, &CPU::IMP, 2 }, // 0x9A
    {},
    {},
    {},
    {},
    {},

    // row 0xA
    {}, // 0xA0
    { "LDA", &CPU::LDA, &CPU::IZX, 6 }, // 0xA1
    {}, // 0xA2
    {}, // 0xA3
    { "LDY", &CPU::LDY, &CPU::ZP0, 3 }, // 0xA4
    { "LDA", &CPU::LDA, &CPU::ZP0, 3 }, // 0xA5
    { "LDX", &CPU::LDX, &CPU::ZP0, 3 }, // 0xA6
    {}, // 0xA7
    {}, // 0xA8
    { "LDA", &CPU::LDA, &CPU::IMM, 2 }, // 0xA9
    {}, // 0xAA
    {}, // 0xAB
    { "LDY", &CPU::LDY, &CPU::ABS, 4 }, // 0xAC
    { "LDA", &CPU::LDY, &CPU::ABS, 4 }, // 0xAD
    { "LDX", &CPU::LDA, &CPU::ABS, 4 }, // 0xAE
    {}, // 0xAF

    // row 0xB
    {}, // 0xB0
    { "LDA", &CPU::LDA, &CPU::IZY, 6 }, // 0xB1
    {}, // 0xB2
    {}, // 0xB3
    { "LDY", &CPU::LDY, &CPU::ZPX, 4 }, // 0xB4
    { "LDA", &CPU::LDA, &CPU::ZPX, 4 }, // 0xB5
    { "LDX", &CPU::LDX, &CPU::ZPY, 4 }, // 0xB6
    {}, // 0xB7
    {}, // 0xB8
    { "LDA", &CPU::LDA, &CPU::ABY, 4 }, // 0xB9
    {}, // 0xBA
    {}, // 0xBB
    { "LDY", &CPU::LDY, &CPU::ABX, 4 }, // 0xBC
    { "LDA", &CPU::LDY, &CPU::ABX, 4 }, // 0xBD
    { "LDX", &CPU::LDA, &CPU::ABY, 4 }, // 0xBE
    {},

    // row 0xC
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0xD
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    {},
    { "CLD", &CPU::CLD, &CPU::IMP, 2 }, // 0xD8
    {},
    {},
    {},
    {},
    {},
    {},
    {},

    // row 0xE
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

    // row 0xF
    {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}
};

CPU::CPU(std::shared_ptr<Bus> bus)
  : m_bus(bus)
{

}

void CPU::reset()
{
    // get address to set program counter to
    uint16_t addr_abs = 0xFFFC;

    // program counter (16 bits)
    uint16_t lo = m_bus->read(addr_abs + 0);
    uint16_t hi = m_bus->read(addr_abs + 1);
    m_pc = (hi << 8) | lo;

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
        // if not, read next opcode...
        m_opcode = m_bus->read(m_pc);
        m_pc++;

        // lookup instruction definition
        if (m_opcode >= s_lookup.size()) {
            throw std::runtime_error("unsupported opcode");
        }

        const auto &instruction = s_lookup[m_opcode];
        std::cout << instruction.name << std::endl;

        // how many cycles should this instruction take?
        m_cycles = instruction.cycles;

        // read from memory if necessary
        (this->*instruction.addr_mode)();

        // execute instruction
        (this->*instruction.operate)();
    }

    m_cycles--;
}

// Addressing modes
//
// `IMP` - Implicit, <>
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
    return 0;
}

// Immediate, <8-bit constant>
uint8_t CPU::IMM()
{
    auto value = m_bus->read(m_pc);
    m_pc++;
    return value;
}

// Zero Page, <8-bit addr>
uint8_t CPU::ZP0()
{
    auto addr = m_bus->read(m_pc);
    m_pc++;
    return m_bus->read(addr);
}

// Zero Page X, <8-bit addr + X>
uint8_t CPU::ZPX()
{
    auto addr = (m_bus->read(m_pc) + m_x) & 0x00FF;
    m_pc++;
    return m_bus->read(addr);
}

// Zero Page Y, <8-bit addr + Y>
uint8_t CPU::ZPY()
{
    auto addr = (m_bus->read(m_pc) + m_y) & 0x00FF;
    m_pc++;
    return m_bus->read(addr);
}

// Relative, <8-bit signed + PC + 2>
uint8_t CPU::REL()
{
    m_pc++;
    auto addr = static_cast<uint16_t>(m_pc)
    + static_cast<int8_t>(m_bus->read(m_pc - 1));
    return m_bus->read(addr);
}

// Absolute, <16-bit addr>
uint8_t CPU::ABS()
{
    auto addr = m_bus->read(m_pc) + (m_bus->read(m_pc + 1) << 8);
    m_pc += 2;
    return m_bus->read(addr);
}

// Absolute X, <16-bit addr + X>
uint8_t CPU::ABX()
{
    auto addr = m_bus->read(m_pc) + (m_bus->read(m_pc + 1) << 8) + m_x;
    m_pc += 2;
    return m_bus->read(addr);
}

// Absolute Y, <16-bit addr + Y>
uint8_t CPU::ABY()
{
    auto addr = m_bus->read(m_pc) + (m_bus->read(m_pc + 1) << 8) + m_y;
    m_pc += 2;
    return m_bus->read(addr);
}

// Indirect <16-bit addr ptr>
uint8_t CPU::IND()
{
    auto addr = m_bus->read(m_pc) + (m_bus->read(m_pc + 1) << 8);
    m_pc += 2;
    auto ptr = m_bus->read(addr) + (m_bus->read(addr + 1) << 8);
    return m_bus->read(ptr);
}

// Indexed indirect X, <8-bit table addr + X>
uint8_t CPU::IZX()
{
    auto addr = (m_bus->read(m_pc) + m_x) & 0x00FF;
    m_pc++;
    auto ptr = m_bus->read(addr) + (m_bus->read((addr + 1) & 0x00FF) << 8);
    return m_bus->read(ptr);
}

// Indexed indirect Y, <8-bit table addr + Y>
uint8_t CPU::IZY()
{
    auto addr = m_bus->read(m_pc);
    m_pc++;
    auto ptr = m_bus->read(addr) + (m_bus->read((addr + 1) & 0x00FF) << 8);
    return m_bus->read(ptr + m_y);
}

// Instructions
//
// See https://www.masswerk.at/6502/6502_instruction_set.html for details

uint8_t CPU::ASL()
{
    return 0;
}

uint8_t CPU::BRK()
{
    return 0;
}

uint8_t CPU::BVS()
{
    return 0;
}

uint8_t CPU::CLD()
{
    return 0;
}

uint8_t CPU::LDA()
{
    return 0;
}

uint8_t CPU::LDX()
{
    return 0;
}

uint8_t CPU::LDY()
{
    return 0;
}

uint8_t CPU::ORA()
{
    return 0;
}

uint8_t CPU::SEI()
{
    return 0;
}

uint8_t CPU::TXS()
{
    return 0;
}

uint8_t CPU::XXX()
{
    return 0;
}
