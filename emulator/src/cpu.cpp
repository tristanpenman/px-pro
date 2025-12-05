#include <iostream>
#include <stdexcept>

#include "bus.h"
#include "cpu.h"

std::vector<CPU::Instruction> CPU::s_lookup{
  { "BRK", &CPU::BRK, &CPU::IMM, 7 }, // 0x00
  { "ORA", &CPU::ORA, &CPU::IZX, 6 }, // 0x01
  { "???", &CPU::XXX, &CPU::IMP, 2 }, // 0x02
  /*
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},

  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
  {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}
  */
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
    (this->*instruction.addrmode)();

    // execute instruction
    (this->*instruction.operate)();
  }

  m_cycles--;
}

uint8_t CPU::IMM()
{
  return 0;
}

uint8_t CPU::IMP()
{
  return 0;
}

uint8_t CPU::IZX()
{
  return 0;
}

uint8_t CPU::BRK()
{
  return 0;
}

uint8_t CPU::ORA()
{
  return 0;
}

uint8_t CPU::XXX()
{
  return 0;
}
