#include <chrono>
#include <cstdint>
#include <memory>

#include <gtest/gtest.h>

#include "bus.h"
#include "cpu.h"
#include "machine.h"

namespace {

class MachineTest : public testing::Test
{
protected:
    void SetUp() override
    {
        // An infinite absolute jump keeps the CPU on implemented instructions.
        bus_.write(0x0080, 0x4C);
        bus_.write(0x0081, 0x80);
        bus_.write(0x0082, 0x00);
        bus_.write(0xFFFC, 0x80);
        bus_.write(0xFFFD, 0x00);

        cpu_ = std::make_unique<CPU>(bus_);
        cpu_->reset();
        machine_ = std::make_unique<Machine>(*cpu_);
    }

    Bus bus_;
    std::unique_ptr<CPU> cpu_;
    std::unique_ptr<Machine> machine_;
};

TEST_F(MachineTest, RunsCpuAtRoundedDivideBySixFrequency)
{
    EXPECT_EQ(machine_->runFor(std::chrono::microseconds(1)), 4);
    EXPECT_EQ(machine_->runFor(std::chrono::milliseconds(1)), 4'190);
}

TEST_F(MachineTest, CarriesFractionalCyclesBetweenUpdates)
{
    EXPECT_EQ(machine_->runFor(std::chrono::nanoseconds(100)), 0);
    EXPECT_EQ(machine_->runFor(std::chrono::nanoseconds(150)), 1);
}

TEST_F(MachineTest, LimitsCatchUpToOneHundredMilliseconds)
{
    EXPECT_EQ(machine_->runFor(std::chrono::seconds(1)), 419'047);
}

TEST_F(MachineTest, ResetsTimingOriginWhenExecutionRestarts)
{
    const auto start = Machine::Clock::time_point{};
    machine_->start(start);
    EXPECT_EQ(machine_->update(start + std::chrono::microseconds(1)), 4);

    machine_->stop();
    EXPECT_EQ(machine_->update(start + std::chrono::seconds(10)), 0);

    const auto restart = start + std::chrono::seconds(20);
    machine_->start(restart);
    EXPECT_EQ(machine_->update(restart + std::chrono::microseconds(1)), 4);
}

}  // namespace
