#include <fstream>

#include "bus.h"

uint8_t Bus::read(uint16_t addr)
{
  return m_ram[addr];
}

void Bus::write(uint16_t addr, uint8_t value)
{
  m_ram[addr] = value;
}

bool Bus::load(std::string path)
{
  std::ifstream fs(path, std::ios::binary);

  if (!fs.is_open()) {
    return false;
  }

  fs.read(reinterpret_cast<char*>(m_ram), 0x10000);

  return true;
}
