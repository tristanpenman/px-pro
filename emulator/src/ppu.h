#pragma once

#include <cstdint>

class PPU
{
public:
    explicit PPU(uint8_t* cpu_memory);

    uint8_t read(uint16_t addr) const;
    void write(uint16_t addr, uint8_t value);

private:
    uint8_t* m_cpu_memory;
};
