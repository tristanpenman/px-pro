#include "ppu.h"

#include <array>

PPU::PPU() = default;

uint8_t PPU::read(const uint32_t addr) const
{
    if (addr >= kRegisterBase && addr < kRegisterBase + kRegisterSize) {
        return m_registers[addr - kRegisterBase];
    }

    if (addr >= kFramebufferBase && addr < kFramebufferBase + kFramebufferSize) {
        return m_framebuffer[addr - kFramebufferBase];
    }

    return 0;
}

void PPU::write(const uint32_t addr, const uint8_t value)
{
    if (addr >= kRegisterBase && addr < kRegisterBase + kRegisterSize) {
        m_registers[addr - kRegisterBase] = value;
        return;
    }

    if (addr >= kFramebufferBase && addr < kFramebufferBase + kFramebufferSize) {
        m_framebuffer[addr - kFramebufferBase] = value;
    }
}

std::array<uint8_t, PPU::kFramebufferWidth * PPU::kFramebufferHeight * 3> PPU::rgb_buffer() const
{
    std::array<uint8_t, kFramebufferWidth * kFramebufferHeight * 3> buffer = {};

    constexpr uint32_t kPixels = kFramebufferWidth * kFramebufferHeight;

    for (uint32_t pixel = 0; pixel < kPixels; ++pixel) {
        const uint32_t src_index = pixel * 3 / 2;
        uint16_t pixel_12;

        if ((pixel & 1U) == 0) {
            pixel_12 = static_cast<uint16_t>(m_framebuffer[src_index])
                | (static_cast<uint16_t>(m_framebuffer[src_index + 1] & 0x0F) << 8);
        } else {
            pixel_12 = static_cast<uint16_t>(m_framebuffer[src_index] >> 4)
                | (static_cast<uint16_t>(m_framebuffer[src_index + 1]) << 4);
        }

        const uint8_t r = static_cast<uint8_t>(((pixel_12 >> 8) & 0x0F) * 17);
        const uint8_t g = static_cast<uint8_t>(((pixel_12 >> 4) & 0x0F) * 17);
        const uint8_t b = static_cast<uint8_t>((pixel_12 & 0x0F) * 17);

        const uint32_t dst_index = pixel * 3;
        buffer[dst_index + 0] = r;
        buffer[dst_index + 1] = g;
        buffer[dst_index + 2] = b;
    }

    return buffer;
}
