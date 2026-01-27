#include <fstream>

#include "bus.h"
#include "ppu.h"

Bus::Bus()
  : m_ppu(std::make_unique<PPU>(m_ram))
{
    // nothing here
}

uint8_t Bus::read(uint16_t addr)
{
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        return m_ppu->read(addr);
    }

    return m_ram[addr];
}

void Bus::write(uint16_t addr, uint8_t value)
{
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        m_ppu->write(addr, value);
        return;
    }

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
