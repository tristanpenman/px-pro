#include <cstddef>
#include <cstdint>
#include <string_view>

#include <gtest/gtest.h>

#include "bus.h"
#include "cpu.h"

namespace {

constexpr uint16_t kBootState = 0x02FF;
constexpr uint16_t kBannerBuffer = 0x0300;
constexpr std::string_view kBanner = "PX PRO BIOS M1";
constexpr uint16_t kBannerBufferSize = 32;
constexpr int kBootCycleLimit = 250'000;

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

    Bus bus_;
    CPU cpu_{bus_};
};

TEST_F(BiosTest, BootCopiesBannerToRam)
{
    for (uint16_t i = 0; i < kBannerBufferSize; ++i) {
        bus_.write(kBannerBuffer + i, 0xFF);
    }

    ASSERT_NO_FATAL_FAILURE(boot());

    for (std::size_t i = 0; i < kBanner.size(); ++i) {
        EXPECT_EQ(bus_.read(kBannerBuffer + i), kBanner[i]);
    }
    for (std::size_t i = kBanner.size(); i < kBannerBufferSize; ++i) {
        EXPECT_EQ(bus_.read(kBannerBuffer + i), 0);
    }
}

}  // namespace
