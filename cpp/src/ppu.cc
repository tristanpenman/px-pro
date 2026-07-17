#include "ppu.h"

#include <algorithm>
#include <array>

PPU::PPU() = default;

namespace {

uint16_t unpackPaletteEntry(const uint8_t* palette, const uint8_t entryIndex)
{
    const uint32_t byteIndex = entryIndex * 3 / 2;

    if ((entryIndex & 1U) == 0) {
        return static_cast<uint16_t>(palette[byteIndex]) |
               static_cast<uint16_t>(palette[byteIndex + 1] & 0x0F) << 8;
    }

    return static_cast<uint16_t>(palette[byteIndex] >> 4) |
           static_cast<uint16_t>(palette[byteIndex + 1]) << 4;
}

}  // namespace

uint8_t PPU::read(const uint32_t addr) const
{
    if (addr >= kRegisterBase && addr < kRegisterEnd) {
        return registers_[addr - kRegisterBase];
    }

    if (addr >= kGraphicsBase && addr < kGraphicsEnd) {
        return data_[addr - kGraphicsBase];
    }

    return 0;
}

void PPU::write(const uint32_t addr, const uint8_t value)
{
    if (addr >= kRegisterBase && addr < kRegisterEnd) {
        registers_[addr - kRegisterBase] = value;
        return;
    }

    if (addr >= kGraphicsBase && addr < kGraphicsEnd) {
        data_[addr - kGraphicsBase] = value;
    }
}

std::array<uint8_t, PPU::kFramebufferWidth * PPU::kFramebufferHeight * 3> PPU::rgbBuffer() const
{
    std::array<uint8_t, kFramebufferWidth * kFramebufferHeight * 3> buffer = {};
    const uint32_t scrollX = std::min<uint32_t>(registers_[kScrollXRegister - kRegisterBase], kMaxScrollX);
    const uint32_t scrollY = std::min<uint32_t>(registers_[kScrollYRegister - kRegisterBase], kMaxScrollY);

    for (uint32_t screenY = 0; screenY < kFramebufferHeight; ++screenY) {
        const uint32_t sourceY = screenY + scrollY;

        // find y tile location
        const uint32_t tileIndexY = sourceY / 8;
        const uint32_t tilePxY = sourceY % 8;

        for (uint32_t screenX = 0; screenX < kFramebufferWidth; ++screenX) {
            const uint32_t sourceX = screenX + scrollX;

            // find x tile location
            const uint32_t tileIndexX = sourceX / 8;
            const uint32_t tilePxX = sourceX % 8;

            // tile entry
            const auto tileIndex = data_[kTilemapBase + tileIndexY * kTilemapWidth + tileIndexX];
            const auto tileEntry = data_[kTileData + tileIndex * kTileSide * kTileSide + tilePxY * kTileSide + tilePxX];

            const uint16_t pixel12 = unpackPaletteEntry(&data_[kPaletteBase], tileEntry);

            // convert to 24-bit RGB
            const auto r = static_cast<uint8_t>((pixel12 >> 8 & 0x0F) * 17);
            const auto g = static_cast<uint8_t>((pixel12 >> 4 & 0x0F) * 17);
            const auto b = static_cast<uint8_t>((pixel12 >> 0 & 0x0F) * 17);

            // destination index in framebuffer
            const uint32_t dstIndex = (screenY * kFramebufferWidth + screenX) * 3;
            buffer[dstIndex + 0] = r;
            buffer[dstIndex + 1] = g;
            buffer[dstIndex + 2] = b;
        }
    }

    return buffer;
}
