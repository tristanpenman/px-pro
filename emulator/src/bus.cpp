#include <algorithm>
#include <fstream>

#include "bus.h"

#include <iostream>

#include "ppu.h"

Bus::Bus()
  : m_ppu(std::make_unique<PPU>())
{
    // nothing here
}

uint8_t Bus::read(const uint16_t addr) const
{
    if (addr <= 0x07FF) {
        return m_ram[addr];
    }

    if (addr >= 0x2000 && addr <= 0x2FFF) {
        return m_ppu->read(addr);
    }

    if (addr >= 0x8000 && addr <= 0x87FF) {
        return m_rom[addr - 0x8000];
    }

    if (addr == 0xFFFC) {
        return 0x00;
    }

    if (addr == 0xFFFD) {
        return 0x80;
    }

    return 0;
}

void Bus::write(const uint16_t addr, const uint8_t value)
{
    if (addr <= 0x07FF) {
        m_ram[addr] = value;
        return;
    }

    if (addr >= 0x2000 && addr <= 0x2FFF) {
        m_ppu->write(addr, value);
    }
}

bool Bus::load(const std::string &path)
{
    std::ifstream fs(path, std::ios::binary);
    if (!fs.good()) {
        std::cout << "Failed to open " << path << std::endl;
        return false;
    }

    std::ranges::fill(m_rom, 0);
    fs.read(reinterpret_cast<char*>(m_rom), sizeof(m_rom));

    return fs.good() || fs.gcount() > 0;
}
