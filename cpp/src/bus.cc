#include "bus.h"

#include <algorithm>
#include <fstream>
#include <iostream>

#include "ppu.h"

Bus::Bus()
    : ppu_(std::make_unique<PPU>())
{
}

Bus::~Bus() = default;

uint8_t Bus::read(const uint16_t addr) const
{
    if (addr <= 0x07FF) {
        return ram_[addr];
    }

    if (addr >= 0x2000 && addr <= 0x2FFF) {
        return ppu_->read(addr);
    }

    if (addr >= 0x4000 && addr <= 0x7FFF) {
        return ppu_->read(addr);
    }

    if (addr >= 0x8000 && addr <= 0x87FF) {
        return rom_[addr - 0x8000];
    }

    if (addr >= 0xFFFC && addr <= 0xFFFD) {
        return res_[addr - 0xFFFC];
    }

    if (addr >= 0xFFFE && addr <= 0xFFFF) {
        return irq_[addr - 0xFFFE];
    }

    return 0;
}

void Bus::write(const uint16_t addr, const uint8_t value)
{
    // System memory
    if (addr <= 0x07FF) {
        ram_[addr] = value;
        return;
    }

    // PPU memory
    if (addr >= 0x2000 && addr <= 0x2FFF) {
        ppu_->write(addr, value);
        return;
    }

    if (addr >= 0x4000 && addr <= 0x7FFF) {
        ppu_->write(addr, value);
        return;
    }

    // Reset vector
    if (addr >= 0xFFFC && addr <= 0xFFFD) {
        res_[addr - 0xFFFC] = value;
        return;
    }

    // IRQ vector
    if (addr >= 0xFFFE && addr <= 0xFFFF) {
        irq_[addr - 0xFFFE] = value;
        return;
    }

    std::cout << "Write out of range: " << addr << std::endl;
}

bool Bus::load(const std::string& path)
{
    std::ifstream fs(path, std::ios::binary);
    if (!fs.good()) {
        std::cout << "Failed to open " << path << std::endl;
        return false;
    }

    std::ranges::fill(rom_, 0);
    fs.read(reinterpret_cast<char*>(rom_), sizeof(rom_));

    return fs.good() || fs.gcount() > 0;
}

const PPU& Bus::ppu() const
{
    return *ppu_;
}
