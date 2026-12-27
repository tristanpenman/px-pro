#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "bus.h"
#include "cpu.h"
#include "ppu.h"

namespace {

constexpr uint16_t kBootState = 0x02FF;
constexpr uint16_t kBannerBuffer = 0x0300;
constexpr std::string_view kBanner = "PX PRO BIOS M1";
constexpr uint16_t kBannerColumn = 1;
constexpr uint16_t kBannerRow = 1;
constexpr uint16_t kTilemapStart = PPU::kGraphicsBase + PPU::kTilemapBase;
constexpr int kBootCycleLimit = 250'000;

constexpr uint16_t tileAddress(const uint16_t row, const uint16_t column)
{
    return kTilemapStart + row * PPU::kTilemapWidth + column;
}

constexpr uint8_t glyphId(const char character)
{
    return static_cast<uint8_t>(character - ' ');
}

std::optional<uint16_t> findBiosLabel(const std::string_view name)
{
    std::ifstream labels(PX_TEST_BIOS_DIR "/bios.lbl");
    std::string directive;
    std::string label;
    uint16_t address;
    while (labels >> directive >> std::hex >> address >> label) {
        if (label == name) {
            return address;
        }
    }
    return std::nullopt;
}

class BiosTest : public testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(bus_.load(PX_TEST_BIOS_DIR "/bios.bin"));
    }

    void boot()
    {
        cpu_.reset();
        for (int cycle = 0; cycle < kBootCycleLimit && bus_.read(kBootState) != 1; ++cycle) {
            cpu_.step();
        }
        ASSERT_EQ(bus_.read(kBootState), 1) << "BIOS exceeded its boot cycle budget";
    }

    void callTextPutsAt(const uint16_t routine, const uint8_t row, const uint8_t column)
    {
        constexpr uint16_t kCaller = 0x0200;
        constexpr uint16_t kReturn = kCaller + 7;
        const std::array<uint8_t, 7> caller{
            0xA9, column, // LDA #column
            0xA2, row,    // LDX #row
            0x20, static_cast<uint8_t>(routine), static_cast<uint8_t>(routine >> 8), // JSR
        };
        for (std::size_t i = 0; i < caller.size(); ++i) {
            bus_.write(kCaller + i, caller[i]);
        }
        bus_.write(0xFFFC, static_cast<uint8_t>(kCaller));
        bus_.write(0xFFFD, static_cast<uint8_t>(kCaller >> 8));
        cpu_.reset();

        for (int cycle = 0; cycle < 2'000; ++cycle) {
            cpu_.step();
            // The PC also reaches kReturn while fetching the JSR operand.
            if (cpu_.getRegPC() == kReturn && cpu_.getRegSP() == 0xFD) {
                return;
            }
        }
        FAIL() << "text_puts_at did not return";
    }

    Bus bus_;
    CPU cpu_{bus_};
};

TEST_F(BiosTest, BootDrawsBannerAndPreservesRamCopy)
{
    for (uint16_t i = 0; i < 32; ++i) {
        bus_.write(kBannerBuffer + i, 0xFF);
    }
    for (uint16_t i = 0; i < PPU::kTilemapSize; ++i) {
        bus_.write(kTilemapStart + i, glyphId('X'));
    }
    bus_.write(PPU::kScrollXRegister, 8);
    bus_.write(PPU::kScrollYRegister, 8);

    ASSERT_NO_FATAL_FAILURE(boot());

    for (std::size_t i = 0; i < kBanner.size(); ++i) {
        EXPECT_EQ(bus_.read(kBannerBuffer + i), kBanner[i]);
        EXPECT_EQ(bus_.read(tileAddress(kBannerRow, kBannerColumn + i)), glyphId(kBanner[i]));
    }
    for (std::size_t i = kBanner.size(); i < 32; ++i) {
        EXPECT_EQ(bus_.read(kBannerBuffer + i), 0);
    }
    EXPECT_EQ(bus_.read(tileAddress(kBannerRow, kBannerColumn + kBanner.size())), glyphId(' '));
    EXPECT_EQ(bus_.read(tileAddress(31, 63)), glyphId(' '));

    const auto rgb = bus_.ppu().rgbBuffer();
    constexpr auto pixel = (kBannerRow * 8 * PPU::kFramebufferWidth + kBannerColumn * 8) * 3;
    for (int channel = 0; channel < 3; ++channel) {
        EXPECT_EQ(rgb[pixel + channel], 0xFF);
        EXPECT_EQ(rgb[pixel + 6 * 3 + channel], 0x00);
    }
}

TEST_F(BiosTest, TextPutsAtUsesRowStrideAndClipsAtScreenEdge)
{
    const auto routine = findBiosLabel(".text_puts_at");
    const auto source = findBiosLabel(".text_source");
    ASSERT_TRUE(routine.has_value());
    ASSERT_TRUE(source.has_value());
    ASSERT_NO_FATAL_FAILURE(boot());

    constexpr uint16_t kString = 0x04FE;
    constexpr std::array<uint8_t, 5> input{ 'A', 0x80, 0x1F, 'Z', 0 };
    for (std::size_t i = 0; i < input.size(); ++i) {
        bus_.write(kString + i, input[i]);
    }
    bus_.write(*source, static_cast<uint8_t>(kString));
    bus_.write(*source + 1, static_cast<uint8_t>(kString >> 8));

    bus_.write(tileAddress(3, 40), glyphId('!'));
    ASSERT_NO_FATAL_FAILURE(callTextPutsAt(*routine, 3, 37));

    EXPECT_EQ(bus_.read(tileAddress(3, 36)), glyphId(' '));
    EXPECT_EQ(bus_.read(tileAddress(3, 37)), glyphId('A'));
    EXPECT_EQ(bus_.read(tileAddress(3, 38)), glyphId('?'));
    EXPECT_EQ(bus_.read(tileAddress(3, 39)), glyphId('?'));
    EXPECT_EQ(bus_.read(tileAddress(3, 40)), glyphId('!'));

    ASSERT_NO_FATAL_FAILURE(callTextPutsAt(*routine, 3, 40));
    ASSERT_NO_FATAL_FAILURE(callTextPutsAt(*routine, 28, 0));
    EXPECT_EQ(bus_.read(tileAddress(3, 40)), glyphId('!'));
    EXPECT_EQ(bus_.read(tileAddress(28, 0)), glyphId(' '));
}

}  // namespace
