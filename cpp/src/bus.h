#pragma once

#include <cstdint>
#include <memory>
#include <string>

class PPU;

class Bus
{
public:
    Bus();

    [[nodiscard]] uint8_t read(uint16_t addr) const;

    void write(uint16_t addr, uint8_t value);

    bool load(const std::string &path);

    [[nodiscard]] const PPU& ppu() const;

private:
    std::shared_ptr<PPU> ppu_;

    uint8_t ram_[0x0800] = {}; // 2KB
    uint8_t rom_[0x8000] = {}; // 32KB

    // Reset vector
    uint8_t res_[0x02] = { 0x00, 0x80 };

    // irq vector
    uint8_t irq_[0x02] = { 0x00, 0x00 };
};
