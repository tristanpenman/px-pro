#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "bus.h"
#include "cpu.h"

namespace {
    constexpr uint16_t kProgramStart = 0x0080;
    constexpr uint16_t kResetVector = 0xFFFC;
    constexpr uint16_t kIrqVector = 0xFFFE;
}

class CpuTest : public ::testing::Test
{
protected:
    struct CpuState
    {
        std::optional<uint8_t> a;
        std::optional<uint8_t> x;
        std::optional<uint8_t> y;
        std::optional<uint8_t> sp;
        std::optional<uint16_t> pc;
        std::optional<uint8_t> status;
    };

    struct MemoryCell
    {
        uint16_t addr;
        uint8_t value;
    };

    struct OpcodeTestCase
    {
        std::string name;
        std::vector<uint8_t> opcode;
        CpuState pre_cpu;
        std::vector<MemoryCell> pre_memory;
        CpuState post_cpu;
        std::vector<MemoryCell> post_memory;
    };

    void SetUp() override
    {
        bus = std::make_shared<Bus>();
        cpu = std::make_unique<CPU>(bus);
    }

    void WriteProgram(const uint16_t start, const std::vector<uint8_t>& program)
    {
        uint16_t addr = start;
        for (const auto byte : program) {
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

    void ApplyCpuState(const CpuState &state)
    {
        if (state.a.has_value()) {
            cpu->setRegA(*state.a);
        }

        if (state.x.has_value()) {
            cpu->setRegX(*state.x);
        }

        if (state.y.has_value()) {
            cpu->setRegY(*state.y);
        }

        if (state.sp.has_value()) {
            cpu->setRegSP(*state.sp);
        }

        if (state.status.has_value()) {
            cpu->setStatus(*state.status);
        }
    }

    void ExpectCpuState(const CpuState &state) const
    {
        if (state.a.has_value()) {
            EXPECT_EQ(cpu->a(), *state.a);
        }

        if (state.x.has_value()) {
            EXPECT_EQ(cpu->x(), *state.x);
        }

        if (state.y.has_value()) {
            EXPECT_EQ(cpu->y(), *state.y);
        }

        if (state.sp.has_value()) {
            EXPECT_EQ(cpu->sp(), *state.sp);
        }

        if (state.pc.has_value()) {
            EXPECT_EQ(cpu->pc(), *state.pc);
        }

        if (state.status.has_value()) {
            EXPECT_EQ(cpu->status(), *state.status);
        }
    }

    void WriteMemory(const std::vector<MemoryCell> &cells)
    {
        for (const auto &[addr, value] : cells) {
            bus->write(addr, value);
        }
    }

    void ExpectMemory(const std::vector<MemoryCell> &cells) const
    {
        for (const auto &[addr, value] : cells) {
            EXPECT_EQ(bus->read(addr), value);
        }
    }

    void RunOpcodeTestCase(const OpcodeTestCase &test_case)
    {
        SetResetVector(kProgramStart);
        WriteProgram(kProgramStart, test_case.opcode);
        WriteMemory(test_case.pre_memory);

        cpu->reset();
        ApplyCpuState(test_case.pre_cpu);
        cpu->step();

        SCOPED_TRACE(test_case.name);
        ExpectCpuState(test_case.post_cpu);
        ExpectMemory(test_case.post_memory);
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
    WriteProgram(kProgramStart, { 0xAC, 0x23, 0x01 });
    bus->write(0x0123, 0x81);

    ResetAndStep();

    EXPECT_EQ(cpu->y(), 0x81);
    EXPECT_EQ(cpu->pc(), kProgramStart + 3);
}

TEST_F(CpuTest, OraZeroPageCombinesWithAccumulator)
{
    RunOpcodeTestCase({
        .name = "ORA $20",
        .opcode = { 0x05, 0x20 },
        .pre_cpu = { .a = 0x0F },
        .pre_memory = { { .addr = 0x0020, .value = 0xF0 } },
        .post_cpu = { .a = 0xFF, .pc = kProgramStart + 2 },
    });
}

TEST_F(CpuTest, AndImmediateMasksAccumulator)
{
    RunOpcodeTestCase({
        .name = "AND #$0F",
        .opcode = { 0x29, 0x0F },
        .pre_cpu = { .a = 0xF0 },
        .post_cpu = {
            .a = 0x00,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, AslZeroPageShiftsMemoryAndSetsCarry)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x06, 0x10 });
    bus->write(0x0010, 0x81);

    ResetAndStep();

    EXPECT_EQ(bus->read(0x0010), 0x02);
    EXPECT_EQ(cpu->status() & CPU::kCarry, CPU::kCarry);
    EXPECT_EQ(cpu->status() & CPU::kNegative, 0);
}

TEST_F(CpuTest, AslAccumulatorShiftsRegister)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x0A });

    cpu->reset();
    cpu->setRegA(0x40);
    cpu->step();

    EXPECT_EQ(cpu->a(), 0x80);
    EXPECT_EQ(cpu->status() & CPU::kNegative, CPU::kNegative);
    EXPECT_EQ(cpu->status() & CPU::kCarry, 0);
}

TEST_F(CpuTest, LdaAbsoluteLoadsAccumulator)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0xAD, 0x23, 0x01 });
    bus->write(0x0123, 0x55);

    ResetAndStep();

    EXPECT_EQ(cpu->a(), 0x55);
}

TEST_F(CpuTest, TxsTransfersXToStackPointer)
{
    RunOpcodeTestCase({
        .name = "TXS",
        .opcode = { 0x9A },
        .pre_cpu = { .x = 0xCC },
        .post_cpu = { .sp = 0xCC, .pc = kProgramStart + 1 },
    });
}

TEST_F(CpuTest, SeiSetsInterruptDisableFlag)
{
    SetResetVector(kProgramStart);
    WriteProgram(kProgramStart, { 0x78 });

    ResetAndStep();

    EXPECT_EQ(cpu->status() & CPU::kInterruptDisable, CPU::kInterruptDisable);
}

TEST_F(CpuTest, ClcClearsCarryFlag)
{
    RunOpcodeTestCase({
        .name = "CLC",
        .opcode = { 0x18 },
        .pre_cpu = { .status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry) },
        .post_cpu = { .status = static_cast<uint8_t>(CPU::kUnused), .pc = kProgramStart + 1 },
    });
}

TEST_F(CpuTest, CldClearsDecimalFlag)
{
    RunOpcodeTestCase({
        .name = "CLD",
        .opcode = { 0xD8 },
        .pre_cpu = { .status = static_cast<uint8_t>(CPU::kUnused | CPU::kDecimal) },
        .post_cpu = { .status = static_cast<uint8_t>(CPU::kUnused), .pc = kProgramStart + 1 },
    });
}

TEST_F(CpuTest, CmpImmediateSetsCarryWhenAccumulatorIsGreaterOrEqual)
{
    RunOpcodeTestCase({
        .name = "CMP #$2F",
        .opcode = { 0xC9, 0x2F },
        .pre_cpu = { .a = 0x30 },
        .post_cpu = {
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry),
        },
    });
}

TEST_F(CpuTest, TaxTransfersAccumulatorToXAndSetsNegative)
{
    RunOpcodeTestCase({
        .name = "TAX",
        .opcode = { 0xAA },
        .pre_cpu = { .a = 0x80 },
        .post_cpu = {
            .x = 0x80,
            .pc = kProgramStart + 1,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kNegative),
        },
    });
}

TEST_F(CpuTest, JsrPushesReturnAddressAndUpdatesProgramCounter)
{
    RunOpcodeTestCase({
        .name = "JSR $1234",
        .opcode = { 0x20, 0x34, 0x12 },
        .post_cpu = { .pc = 0x1234, .sp = 0xFB },
        .post_memory = {
            { .addr = 0x01FD, .value = static_cast<uint8_t>((kProgramStart + 2) >> 8) },
            { .addr = 0x01FC, .value = static_cast<uint8_t>((kProgramStart + 2) & 0x00FF) },
        },
    });
}

TEST_F(CpuTest, RtsRestoresReturnAddressFromStack)
{
    RunOpcodeTestCase({
        .name = "RTS",
        .opcode = { 0x60 },
        .pre_cpu = { .sp = 0xFB },
        .pre_memory = {
            { .addr = 0x01FC, .value = static_cast<uint8_t>((kProgramStart + 2) & 0x00FF) },
            { .addr = 0x01FD, .value = static_cast<uint8_t>((kProgramStart + 2) >> 8) },
        },
        .post_cpu = { .pc = kProgramStart + 3, .sp = 0xFD },
    });
}

TEST_F(CpuTest, EorImmediateXorsAccumulator)
{
    RunOpcodeTestCase({
        .name = "EOR #$3C",
        .opcode = { 0x49, 0x3C },
        .pre_cpu = { .a = 0x3C },
        .post_cpu = {
            .a = 0x00,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, DecZeroPageDecrementsMemory)
{
    RunOpcodeTestCase({
        .name = "DEC $20",
        .opcode = { 0xC6, 0x20 },
        .pre_memory = { { .addr = 0x0020, .value = 0x00 } },
        .post_cpu = {
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kNegative),
        },
        .post_memory = { { .addr = 0x0020, .value = 0xFF } },
    });
}

TEST_F(CpuTest, DexImplicitDecrementsXAndSetsZero)
{
    RunOpcodeTestCase({
        .name = "DEX",
        .opcode = { 0xCA },
        .pre_cpu = { .x = 0x01 },
        .post_cpu = {
            .x = 0x00,
            .pc = kProgramStart + 1,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, IncZeroPageIncrementsMemory)
{
    RunOpcodeTestCase({
        .name = "INC $30",
        .opcode = { 0xE6, 0x30 },
        .pre_memory = { { .addr = 0x0030, .value = 0x7F } },
        .post_cpu = {
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kNegative),
        },
        .post_memory = { { .addr = 0x0030, .value = 0x80 } },
    });
}

TEST_F(CpuTest, BvsBranchesWhenOverflowSet)
{
    RunOpcodeTestCase({
        .name = "BVS +5",
        .opcode = { 0x70, 0x05 },
        .pre_cpu = { .status = static_cast<uint8_t>(CPU::kUnused | CPU::kOverflow) },
        .post_cpu = { .pc = static_cast<uint16_t>(kProgramStart + 2 + 0x05) },
    });
}

TEST_F(CpuTest, BrkPushesStateAndJumpsToIrqVector)
{
    SetResetVector(kProgramStart);
    SetIrqVector(0x9000);
    WriteProgram(kProgramStart, { 0x00 });

    RunOpcodeTestCase({
        .name = "BRK",
        .opcode = { 0x00 },
        .post_cpu = { .pc = 0x9000, .sp = 0xFA },
        .post_memory = {
            { .addr = 0x01FD, .value = static_cast<uint8_t>((kProgramStart + 2) >> 8) },
            { .addr = 0x01FC, .value = static_cast<uint8_t>((kProgramStart + 2) & 0x00FF) },
            { .addr = 0x01FB, .value = static_cast<uint8_t>(CPU::kUnused | CPU::kBreak) },
        },
    });
}

TEST_F(CpuTest, OpcodeHarnessSupportsTableDrivenCases)
{
    std::vector<OpcodeTestCase> cases = {
        {
            .name = "LDA #$42",
            .opcode = { 0xA9, 0x42 },
            .post_cpu = { .a = 0x42, .pc = kProgramStart + 2 },
        },
        {
            .name = "STA $0123",
            .opcode = { 0x8D, 0x23, 0x01 },
            .pre_cpu = { .a = 0x5A },
            .post_cpu = { .pc = kProgramStart + 3 },
            .post_memory = { { .addr = 0x0123, .value = 0x5A } },
        },
    };

    for (const auto &test_case : cases) {
        RunOpcodeTestCase(test_case);
    }
}
