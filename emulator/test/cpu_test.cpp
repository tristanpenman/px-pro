#include <initializer_list>
#include <memory>

#include <gtest/gtest.h>

#include "bus.h"
#include "cpu.h"

namespace {
constexpr uint16_t kProgramStart = 0x8000;
constexpr uint16_t kResetVector = 0xFFFC;
constexpr uint16_t kIrqVector = 0xFFFE;
}

class CpuTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        bus = std::make_shared<Bus>();
        cpu = std::make_unique<CPU>(bus);
    }

    void WriteProgram(const uint16_t start, const std::initializer_list<uint8_t> program)
    {
        uint16_t addr = start;
        for (auto byte : program) {
            bus->write(addr, byte);
            addr++;
        }
    }

    void SetResetVector(const uint16_t start)
    {
        bus->write(kResetVector, static_cast<uint8_t>(start & 0x00FF));
        bus->write(kResetVector + 1, static_cast<uint8_t>((start & 0xFF00) >> 8));
    }

    void SetIrqVector(const uint16_t start)
    {
        bus->write(kIrqVector, static_cast<uint8_t>(start & 0x00FF));
        bus->write(kIrqVector + 1, static_cast<uint8_t>((start & 0xFF00) >> 8));
    }

    void ResetAndStep()
    {
        cpu->reset();
        cpu->step();
    }

    std::shared_ptr<Bus> bus;
    std::unique_ptr<CPU> cpu;
};

TEST_F(CpuTest, LdaImmediateLoadsAccumulator)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0xA9, 0x42 });

    ResetAndStep();

    EXPECT_EQ(cpu->a(), 0x42);
    EXPECT_EQ(cpu->pc(), kProgramStart + 2);
}

TEST_F(CpuTest, LdxZeroPageLoadsRegister)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0xA6, 0x10 });
    bus->write(0x0010, 0x7C);

    ResetAndStep();

    EXPECT_EQ(cpu->x(), 0x7C);
    EXPECT_EQ(cpu->pc(), kProgramStart + 2);
}

TEST_F(CpuTest, LdyAbsoluteLoadsRegister)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0xAC, 0x34, 0x12 });
    bus->write(0x1234, 0x81);

    ResetAndStep();

    EXPECT_EQ(cpu->y(), 0x81);
    EXPECT_EQ(cpu->pc(), kProgramStart + 3);
}

TEST_F(CpuTest, OraZeroPageCombinesWithAccumulator)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x05, 0x20 });
    bus->write(0x0020, 0xF0);

    cpu->reset();
    cpu->setRegA(0x0F);
    cpu->step();

    EXPECT_EQ(cpu->a(), 0xFF);
}

TEST_F(CpuTest, TxsTransfersXToStackPointer)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x9A });

    cpu->reset();
    cpu->setRegX(0xCC);
    cpu->step();

    EXPECT_EQ(cpu->sp(), 0xCC);
}

TEST_F(CpuTest, SeiSetsInterruptDisableFlag)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x78 });

    ResetAndStep();

    EXPECT_EQ(cpu->status() & CPU::kInterruptDisable, CPU::kInterruptDisable);
}

TEST_F(CpuTest, CldClearsDecimalFlag)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0xD8 });

    cpu->reset();
    cpu->setStatusFlag(CPU::kDecimal, true);
    cpu->step();

    EXPECT_EQ(cpu->status() & CPU::kDecimal, 0);
}

TEST_F(CpuTest, BvsBranchesWhenOverflowSet)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x70, 0x05 });

    cpu->reset();
    cpu->setStatusFlag(CPU::kOverflow, true);
    cpu->step();

    EXPECT_EQ(cpu->pc(), kProgramStart + 2 + 0x05);
}

TEST_F(CpuTest, BrkPushesStateAndJumpsToIrqVector)
{
    SetResetVector(kProgramStart);
    SetIrqVector(0x9000);
    WriteProgram(kProgramStart, { 0x00 });

    ResetAndStep();

    EXPECT_EQ(cpu->pc(), 0x9000);
    EXPECT_EQ(cpu->sp(), 0xFA);
}
