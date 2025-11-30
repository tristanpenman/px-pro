#pragma once

#include <cstdint>
#include <string>

class Bus
{
public:
  uint8_t read(uint16_t addr);
  void write(uint16_t addr, uint8_t value);

  bool load(std::string path);

private:
  uint8_t m_ram[0x10000] = {};
};
