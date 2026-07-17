#include <cstdint>

#include <gtest/gtest.h>

#include "ppu.h"

namespace {

constexpr uint8_t kBlack = 0x00;
constexpr uint8_t kRed = 0xFF;
constexpr uint8_t kGreen = 0xFF;
constexpr uint8_t kYellow = 0xFF;

void setPaletteColour1ToGreen(PPU& ppu)
{
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 1, 0x00);
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 2, 0x0F);
}

void fillTileWithColour(PPU& ppu, const uint8_t tile, const uint8_t colour)
{
    for (uint32_t i = 0; i < PPU::kTileSide * PPU::kTileSide; ++i) {
        ppu.write(
            PPU::kGraphicsBase + PPU::kTileData + tile * PPU::kTileSide * PPU::kTileSide + i,
            colour);
    }
}

void fillTile1WithColour1(PPU& ppu)
{
    fillTileWithColour(ppu, 1, 1);
}

void setTilemapEntry(PPU& ppu, const uint32_t x, const uint32_t y, const uint8_t tile)
{
    ppu.write(PPU::kGraphicsBase + PPU::kTilemapBase + y * PPU::kTilemapWidth + x, tile);
}

void expectTopLeftPixel(const PPU& ppu, const uint8_t r, const uint8_t g, const uint8_t b)
{
    const auto buffer = ppu.rgbBuffer();
    EXPECT_EQ(buffer[0], r);
    EXPECT_EQ(buffer[1], g);
    EXPECT_EQ(buffer[2], b);
}

void expectTopLeftPixelIsGreen(const PPU& ppu)
{
    expectTopLeftPixel(ppu, kBlack, kGreen, kBlack);
}

}  // namespace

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

TEST(PpuTest, AdjacentPaletteColoursShareAByte)
{
    PPU ppu;
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 0, 0x00);
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 1, 0x0F);
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 2, 0x0F);
    fillTileWithColour(ppu, 0, 0);
    fillTileWithColour(ppu, 1, 1);
    setTilemapEntry(ppu, 0, 0, 0);
    setTilemapEntry(ppu, 1, 0, 1);

    expectTopLeftPixel(ppu, kRed, kBlack, kBlack);

    ppu.write(PPU::kScrollXRegister, PPU::kTileSide);
    expectTopLeftPixel(ppu, kBlack, kGreen, kBlack);
}

TEST(PpuTest, EvenPaletteColourAfterSharedByteUsesLowByteFirst)
{
    PPU ppu;
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 3, 0xF0);
    ppu.write(PPU::kGraphicsBase + PPU::kPaletteBase + 4, 0x0F);
    fillTileWithColour(ppu, 0, 2);
    setTilemapEntry(ppu, 0, 0, 0);

    expectTopLeftPixel(ppu, kYellow, kYellow, kBlack);
}
