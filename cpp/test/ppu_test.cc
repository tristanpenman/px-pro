#include <cstdint>

#include <gtest/gtest.h>

#include "ppu.h"

namespace {
    constexpr uint8_t kGreen = 0xFF;

    void setPaletteColour1ToGreen(PPU& ppu)
    {
        ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 1, 0x00);
        ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 2, 0x0F);
    }

    void fillTile1WithColour1(PPU& ppu)
    {
        for (uint32_t i = 0; i < PPU::kTileSide * PPU::kTileSide; ++i) {
            ppu.write(PPU::kGraphicsBase + PPU::kTileData + PPU::kTileSide * PPU::kTileSide + i, 1);
        }
    }

    void setTilemapEntry(PPU& ppu, const uint32_t x, const uint32_t y, const uint8_t tile)
    {
        ppu.write(PPU::kGraphicsBase + PPU::kTilemapBase + y * PPU::kTilemapWidth + x, tile);
    }

    void expectTopLeftPixelIsGreen(const PPU& ppu)
    {
        const auto buffer = ppu.rgbBuffer();
        EXPECT_EQ(buffer[0], 0x00);
        EXPECT_EQ(buffer[1], kGreen);
        EXPECT_EQ(buffer[2], 0x00);
    }
}

TEST(PpuTest, ScrollRegistersAreMappedAtRegisterBase)
{
    PPU ppu;

    ppu.write(PPU::kScrollXRegister, 17);
    ppu.write(PPU::kScrollYRegister, 23);

    EXPECT_EQ(ppu.read(PPU::kRegisterBase), 17);
    EXPECT_EQ(ppu.read(PPU::kRegisterBase + 1), 23);
}

TEST(PpuTest, PositiveXScrollMovesOriginLeft)
{
    PPU ppu;
    setPaletteColour1ToGreen(ppu);
    fillTile1WithColour1(ppu);
    setTilemapEntry(ppu, 1, 0, 1);

    ppu.write(PPU::kScrollXRegister, PPU::kTileSide);

    expectTopLeftPixelIsGreen(ppu);
}

TEST(PpuTest, PositiveYScrollMovesOriginUp)
{
    PPU ppu;
    setPaletteColour1ToGreen(ppu);
    fillTile1WithColour1(ppu);
    setTilemapEntry(ppu, 0, 1, 1);

    ppu.write(PPU::kScrollYRegister, PPU::kTileSide);

    expectTopLeftPixelIsGreen(ppu);
}
