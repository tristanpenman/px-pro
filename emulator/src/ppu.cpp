#include "ppu.h"

PPU::PPU() = default;

uint8_t PPU::read(const uint16_t addr) const
{
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        return m_registers[addr - 0x2000];
    }

    return 0;
}

void PPU::write(const uint16_t addr, const uint8_t value)
{
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        m_registers[addr - 0x2000] = value;
    }
}
