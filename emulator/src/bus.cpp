#include "bus.h"

uint8_t Bus::read(uint16_t addr)
{
  return ram[addr];
}

void Bus::write(uint16_t addr, uint8_t value)
{
  ram[addr] = value;
}
