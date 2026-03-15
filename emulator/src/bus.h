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
    std::shared_ptr<PPU> m_ppu;

    uint8_t m_ram[0x0800] = {}; // 2KB
    uint8_t m_rom[0x8000] = {}; // 32KB

    // reset vector
    uint8_t m_res[0x02] = { 0x00, 0x80 };

    // irq vector
    uint8_t m_irq[0x02] = { 0x00, 0x00 };
};
