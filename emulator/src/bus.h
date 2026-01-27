#pragma once

#include <cstdint>
#include <memory>
#include <string>

class PPU;

class Bus
{
public:
    Bus();

    uint8_t read(uint16_t addr);
    void write(uint16_t addr, uint8_t value);

    bool load(std::string path);

private:
    std::shared_ptr<PPU> m_ppu;

    uint8_t m_ram[0x10000] = {};
};
