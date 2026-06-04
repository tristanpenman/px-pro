#include "ppu.h"

#include <array>

PPU::PPU() = default;

uint8_t PPU::read(const uint32_t addr) const
{
    if (addr >= kRegisterBase && addr < kRegisterEnd) {
        return m_registers[addr - kRegisterBase];
    }

    if (addr >= kGraphicsBase && addr < kGraphicsEnd) {
        return m_data[addr - kGraphicsBase];
    }

    return 0;
}

void PPU::write(const uint32_t addr, const uint8_t value)
{
    if (addr >= kRegisterBase && addr < kRegisterEnd) {
        m_registers[addr - kRegisterBase] = value;
        return;
    }

    if (addr >= kGraphicsBase && addr < kGraphicsEnd) {
        m_data[addr - kGraphicsBase] = value;
    }
}

std::array<uint8_t, PPU::kFramebufferWidth * PPU::kFramebufferHeight * 3> PPU::rgb_buffer() const
{
    std::array<uint8_t, kFramebufferWidth * kFramebufferHeight * 3> buffer = {};

    for (uint32_t screenY = 0; screenY < kFramebufferHeight; ++screenY) {
        // find y tile location
        const uint32_t tileIndexY = screenY / 8;
        const uint32_t tilePxY = screenY % 8;

        for (uint32_t screenX = 0; screenX < kFramebufferWidth; ++screenX) {
            // find x tile location
            const uint32_t tileIndexX = screenX / 8;
            const uint32_t tilePxX = screenX % 8;

            // tile entry
            const auto tileIndex = m_data[kTilemapBase + tileIndexY * kTilemapWidth + tileIndexX];
            const auto tileEntry = m_data[kTileData + tileIndex * kTileSide * kTileSide + tilePxY * kTileSide + tilePxX];

            // palette entry
            const auto palIndex = tileEntry * 3 / 2;
            const auto palEntry0 = m_data[kPaletteBase + (palIndex & 0x0F)];
            const auto palEntry1 = m_data[kPaletteBase + (palIndex & 0x0F) + 1];

            // position actual palette entry depends on whether this is an odd or even index
            const auto isEvenIndex = (palIndex & 1U) == 0;
            const uint16_t pixel_12 = isEvenIndex ?
                static_cast<uint16_t>(palEntry0) | static_cast<uint16_t>(palEntry1) << 8 :
                static_cast<uint16_t>(palEntry0 >> 4) | static_cast<uint16_t>(palEntry1) << 4;

            // convert to 24-bit RGB
            const auto r = static_cast<uint8_t>((pixel_12 >> 8 & 0x0F) * 17);
            const auto g = static_cast<uint8_t>((pixel_12 >> 4 & 0x0F) * 17);
            const auto b = static_cast<uint8_t>((pixel_12 >> 0 & 0x0F) * 17);

            // destination index in framebuffer
            const uint32_t dst_index = (screenY * kFramebufferWidth + screenX) * 3;
            buffer[dst_index + 0] = r;
            buffer[dst_index + 1] = g;
            buffer[dst_index + 2] = b;
        }
    }

    return buffer;
}
