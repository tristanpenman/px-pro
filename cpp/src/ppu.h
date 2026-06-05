#pragma once

#include <array>
#include <cstdint>

class PPU
{
public:
    // framebuffer
    static constexpr uint32_t kFramebufferWidth = 320;
    static constexpr uint32_t kFramebufferHeight = 224;

    // palette = 16 colours x 12 bit
    static constexpr uint32_t kColoursPerPalette = 16;
    static constexpr uint32_t kBitsPerPixel = 12;

    // screen = 40 x 28
    static constexpr uint32_t kScreenTileWidth = 40;
    static constexpr uint32_t kScreenTileHeight = 28;
    static constexpr uint32_t kScreenTileCount = kScreenTileWidth * kScreenTileHeight;

    // tilemap = 64 x 32
    static constexpr uint32_t kTilemapWidth = 64;
    static constexpr uint32_t kTilemapHeight = 32;
    static constexpr uint32_t kTilemapSize = kTilemapWidth * kTilemapHeight;
    static constexpr uint32_t kTileSide = 8;

    // memory locations

    static constexpr uint32_t kPaletteBase = 0;
    static constexpr uint32_t kPaletteLen = kBitsPerPixel / 8 * kColoursPerPalette;
    static constexpr uint32_t kTilemapBase = kPaletteBase + kPaletteLen;
    static constexpr uint32_t kTilemapLen = kTilemapWidth * kTilemapHeight;
    static constexpr uint32_t kTileData = kTilemapBase + kTilemapLen;
    static constexpr uint32_t kTileDataLen = kTileSide * kTileSide * 128;

    static constexpr uint32_t kGraphicsBase = 0x4000;
    static constexpr uint32_t kGraphicsEnd = kGraphicsBase + kTileData + kTileDataLen;
    static constexpr uint32_t kGraphicsSize = kGraphicsEnd - kGraphicsBase;

    // registers
    static constexpr uint32_t kRegisterBase = 0x2000;
    static constexpr uint32_t kRegisterSize = 0x1000;
    static constexpr uint32_t kRegisterEnd = kRegisterBase + kRegisterSize;
    static constexpr uint32_t kScrollXRegister = kRegisterBase;
    static constexpr uint32_t kScrollYRegister = kRegisterBase + 1;
    static constexpr uint32_t kMaxScrollX = kTilemapWidth * kTileSide - kFramebufferWidth;
    static constexpr uint32_t kMaxScrollY = kTilemapHeight * kTileSide - kFramebufferHeight;

    PPU();

    /// Read an individual byte of memory
    [[nodiscard]] uint8_t read(uint32_t addr) const;

    /// Write an individual byte of memory
    void write(uint32_t addr, uint8_t value);

    /// Generate the framebuffer
    [[nodiscard]] std::array<uint8_t, kFramebufferWidth * kFramebufferHeight * 3> rgbBuffer() const;

private:
    uint8_t registers_[kRegisterSize] = {};
    uint8_t data_[kGraphicsSize] = {};
};
