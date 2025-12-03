#include "bus.h"
#include "cpu.h"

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
  m_sp = 0x00FD;

  // reset status register (8-bit)
  m_status = kUnused;
}

void CPU::step()
{
  auto inst = m_bus->read(m_pc);
  m_pc++;
}
