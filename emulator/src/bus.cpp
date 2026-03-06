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

    if (addr >= 0x4000 && addr <= 0x7FFF) {
        return m_ppu->read(addr);
    }

    if (addr >= 0x8000 && addr <= 0x87FF) {
        return m_rom[addr - 0x8000];
    }

    if (addr >= 0xFFFC && addr <= 0xFFFD) {
        return m_res[addr - 0xFFFC];
    }

    if (addr >= 0xFFFE && addr <= 0xFFFF) {
        return m_irq[addr - 0xFFFE];
    }

    return 0;
}

void Bus::write(const uint16_t addr, const uint8_t value)
{
    // system memory
    if (addr <= 0x07FF) {
        m_ram[addr] = value;
        return;
    }

    // ppu memory
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        m_ppu->write(addr, value);
        return;
    }

    if (addr >= 0x4000 && addr <= 0x7FFF) {
        m_ppu->write(addr, value);
        return;
    }

    // reset vector
    if (addr >= 0xFFFC && addr <= 0xFFFD) {
        m_res[addr - 0xFFFC] = value;
        return;
    }

    // irq vector
    if (addr >= 0xFFFE && addr <= 0xFFFF) {
        m_irq[addr - 0xFFFE] = value;
        return;
    }

    std::cout << "Write out of range: " << addr << std::endl;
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

const PPU& Bus::ppu() const
{
    return *m_ppu;
}
