#pragma once

#include <array>
#include <cstdint>

class PPU
{
public:
    static constexpr uint32_t kFramebufferWidth = 320;
    static constexpr uint32_t kFramebufferHeight = 240;
    static constexpr uint32_t kFramebufferBpp = 12;
    static constexpr uint32_t kFramebufferSize = (kFramebufferWidth * kFramebufferHeight * kFramebufferBpp) / 8;

    static constexpr uint32_t kRegisterBase = 0x2000;
    static constexpr uint32_t kRegisterSize = 0x1000;

    static constexpr uint32_t kFramebufferBase = 0x4000;

    PPU();

    uint8_t read(uint32_t addr) const;
    void write(uint32_t addr, uint8_t value);

    [[nodiscard]] std::array<uint8_t, kFramebufferWidth * kFramebufferHeight * 3> rgb_buffer() const;

private:
    uint8_t m_registers[kRegisterSize] = {};
    uint8_t m_framebuffer[kFramebufferSize] = {};
};
