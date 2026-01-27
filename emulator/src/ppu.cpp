#include "ppu.h"

PPU::PPU(uint8_t* cpu_memory)
  : m_cpu_memory(cpu_memory)
{
    // nothing here
}

uint8_t PPU::read(uint16_t addr) const
{
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        return m_cpu_memory[addr];
    }

    return 0;
}

void PPU::write(uint16_t addr, uint8_t value)
{
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        m_cpu_memory[addr] = value;
    }
}
