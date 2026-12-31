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

}  // namespace

class CpuTest : public testing::Test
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
        CpuState preCpu;
        std::vector<MemoryCell> preMemory;
        CpuState postCpu;
        std::vector<MemoryCell> postMemory;
    };

    void SetUp() override
    {
        cpu_ = std::make_unique<CPU>(bus_);
    }

    void writeProgram(const uint16_t start, const std::vector<uint8_t>& program)
    {
        uint16_t addr = start;
        for (const auto byte : program) {
            bus_.write(addr, byte);
            addr++;
        }
    }

    void setResetVector(const uint16_t start)
    {
        bus_.write(kResetVector, static_cast<uint8_t>(start & 0x00FF));
        bus_.write(kResetVector + 1, static_cast<uint8_t>((start & 0xFF00) >> 8));
    }

    void setIrqVector(const uint16_t start)
    {
        bus_.write(kIrqVector, static_cast<uint8_t>(start & 0x00FF));
        bus_.write(kIrqVector + 1, static_cast<uint8_t>((start & 0xFF00) >> 8));
    }

    void resetAndStep()
    {
        cpu_->reset();
        cpu_->step();
    }

    void applyCpuState(const CpuState& state)
    {
        if (state.a.has_value()) {
            cpu_->setRegA(*state.a);
        }

        if (state.x.has_value()) {
            cpu_->setRegX(*state.x);
        }

        if (state.y.has_value()) {
            cpu_->setRegY(*state.y);
        }

        if (state.sp.has_value()) {
            cpu_->setRegSP(*state.sp);
        }

        if (state.status.has_value()) {
            cpu_->setStatus(*state.status);
        }
    }

    void expectCpuState(const CpuState& state) const
    {
        if (state.a.has_value()) {
            EXPECT_EQ(cpu_->getRegA(), *state.a);
        }

        if (state.x.has_value()) {
            EXPECT_EQ(cpu_->getRegX(), *state.x);
        }

        if (state.y.has_value()) {
            EXPECT_EQ(cpu_->getRegY(), *state.y);
        }

        if (state.sp.has_value()) {
            EXPECT_EQ(cpu_->getRegSP(), *state.sp);
        }

        if (state.pc.has_value()) {
            EXPECT_EQ(cpu_->getRegPC(), *state.pc);
        }

        if (state.status.has_value()) {
            EXPECT_EQ(cpu_->getStatus(), *state.status);
        }
    }

    void writeMemory(const std::vector<MemoryCell>& cells)
    {
        for (const auto &[addr, value] : cells) {
            bus_.write(addr, value);
        }
    }

    void expectMemory(const std::vector<MemoryCell>& cells) const
    {
        for (const auto &[addr, value] : cells) {
            EXPECT_EQ(bus_.read(addr), value);
        }
    }

    void runOpcodeTestCase(const OpcodeTestCase& testCase)
    {
        setResetVector(kProgramStart);
        writeProgram(kProgramStart, testCase.opcode);
        writeMemory(testCase.preMemory);

        cpu_->reset();
        applyCpuState(testCase.preCpu);
        cpu_->step();

        SCOPED_TRACE(testCase.name);
        expectCpuState(testCase.postCpu);
        expectMemory(testCase.postMemory);
    }

    Bus bus_;
    std::unique_ptr<CPU> cpu_;
};

TEST_F(CpuTest, LdaImmediateLoadsAccumulator)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0xA9, 0x42 });

    resetAndStep();

    EXPECT_EQ(cpu_->getRegA(), 0x42);
    EXPECT_EQ(cpu_->getRegPC(), kProgramStart + 2);
}

TEST_F(CpuTest, LdxZeroPageLoadsRegister)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0xA6, 0x10 });
    bus_.write(0x0010, 0x7C);

    resetAndStep();

    EXPECT_EQ(cpu_->getRegX(), 0x7C);
    EXPECT_EQ(cpu_->getRegPC(), kProgramStart + 2);
}

TEST_F(CpuTest, LdyAbsoluteLoadsRegister)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0xAC, 0x23, 0x01 });
    bus_.write(0x0123, 0x81);

    resetAndStep();

    EXPECT_EQ(cpu_->getRegY(), 0x81);
    EXPECT_EQ(cpu_->getRegPC(), kProgramStart + 3);
}

TEST_F(CpuTest, AdcImmediateAddsAccumulatorAndCarry)
{
    runOpcodeTestCase({
        .name = "ADC #$10",
        .opcode = { 0x69, 0x10 },
        .preCpu = {
            .a = 0x20,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry),
        },
        .postCpu = {
            .a = 0x31,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused),
        },
    });
}

TEST_F(CpuTest, AdcImmediateSetsCarryAndZeroOnUnsignedOverflow)
{
    runOpcodeTestCase({
        .name = "ADC #$01",
        .opcode = { 0x69, 0x01 },
        .preCpu = { .a = 0xFF },
        .postCpu = {
            .a = 0x00,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, AdcImmediateSetsOverflowAndNegativeOnSignedOverflow)
{
    runOpcodeTestCase({
        .name = "ADC #$01",
        .opcode = { 0x69, 0x01 },
        .preCpu = { .a = 0x7F },
        .postCpu = {
            .a = 0x80,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kOverflow | CPU::kNegative),
        },
    });
}

TEST_F(CpuTest, AdcZeroPageXAddsMemoryOperand)
{
    runOpcodeTestCase({
        .name = "ADC $20,X",
        .opcode = { 0x75, 0x20 },
        .preCpu = { .a = 0x05, .x = 0x04 },
        .preMemory = { { .addr = 0x0024, .value = 0x0B } },
        .postCpu = {
            .a = 0x10,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused),
        },
    });
}

TEST_F(CpuTest, OraZeroPageCombinesWithAccumulator)
{
    runOpcodeTestCase({
        .name = "ORA $20",
        .opcode = { 0x05, 0x20 },
        .preCpu = { .a = 0x0F },
        .preMemory = { { .addr = 0x0020, .value = 0xF0 } },
        .postCpu = { .a = 0xFF, .pc = kProgramStart + 2 },
    });
}

TEST_F(CpuTest, AndImmediateMasksAccumulator)
{
    runOpcodeTestCase({
        .name = "AND #$0F",
        .opcode = { 0x29, 0x0F },
        .preCpu = { .a = 0xF0 },
        .postCpu = {
            .a = 0x00,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, AslZeroPageShiftsMemoryAndSetsCarry)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0x06, 0x10 });
    bus_.write(0x0010, 0x81);

    resetAndStep();

    EXPECT_EQ(bus_.read(0x0010), 0x02);
    EXPECT_EQ(cpu_->getStatus() & CPU::kCarry, CPU::kCarry);
    EXPECT_EQ(cpu_->getStatus() & CPU::kNegative, 0);
}

TEST_F(CpuTest, AslAccumulatorShiftsRegister)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0x0A });

    cpu_->reset();
    cpu_->setRegA(0x40);
    cpu_->step();

    EXPECT_EQ(cpu_->getRegA(), 0x80);
    EXPECT_EQ(cpu_->getStatus() & CPU::kNegative, CPU::kNegative);
    EXPECT_EQ(cpu_->getStatus() & CPU::kCarry, 0);
}

TEST_F(CpuTest, LdaAbsoluteLoadsAccumulator)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0xAD, 0x23, 0x01 });
    bus_.write(0x0123, 0x55);

    resetAndStep();

    EXPECT_EQ(cpu_->getRegA(), 0x55);
}

TEST_F(CpuTest, TxsTransfersXToStackPointer)
{
    runOpcodeTestCase({
        .name = "TXS",
        .opcode = { 0x9A },
        .preCpu = { .x = 0xCC },
        .postCpu = { .sp = 0xCC, .pc = kProgramStart + 1 },
    });
}

TEST_F(CpuTest, SeiSetsInterruptDisableFlag)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0x78 });

    resetAndStep();

    EXPECT_EQ(cpu_->getStatus() & CPU::kInterruptDisable, CPU::kInterruptDisable);
}

TEST_F(CpuTest, ClcClearsCarryFlag)
{
    runOpcodeTestCase({
        .name = "CLC",
        .opcode = { 0x18 },
        .preCpu = { .status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry) },
        .postCpu = { .pc = kProgramStart + 1, .status = static_cast<uint8_t>(CPU::kUnused) },
    });
}

TEST_F(CpuTest, CldClearsDecimalFlag)
{
    runOpcodeTestCase({
        .name = "CLD",
        .opcode = { 0xD8 },
        .preCpu = { .status = static_cast<uint8_t>(CPU::kUnused | CPU::kDecimal) },
        .postCpu = { .pc = kProgramStart + 1, .status = static_cast<uint8_t>(CPU::kUnused) },
    });
}

TEST_F(CpuTest, ClearAndSetInstructionsOnlyChangeTheirTargetFlag)
{
    struct FlagInstruction
    {
        const char* name;
        uint8_t opcode;
        CPU::Status flag;
        bool value;
    };

    const FlagInstruction instructions[] = {
        { "CLI", 0x58, CPU::kInterruptDisable, false },
        { "CLV", 0xB8, CPU::kOverflow, false },
        { "SEC", 0x38, CPU::kCarry, true },
        { "SED", 0xF8, CPU::kDecimal, true },
    };

    for (const auto& instruction : instructions) {
        for (unsigned status = 0; status <= 0xFF; ++status) {
            // The unused status bit is always set by the CPU.
            if ((status & CPU::kUnused) == 0) {
                continue;
            }

            SCOPED_TRACE(instruction.name);
            SCOPED_TRACE(status);
            const auto expectedStatus = static_cast<uint8_t>(instruction.value
                ? status | instruction.flag
                : status & ~instruction.flag);
            runOpcodeTestCase({
                .name = instruction.name,
                .opcode = { instruction.opcode, 0xE8 }, // INX follows the flag instruction.
                .preCpu = {
                    .a = 0xA5, .x = 0x42, .y = 0x81, .sp = 0xFD,
                    .status = static_cast<uint8_t>(status),
                },
                .postCpu = {
                    .a = 0xA5, .x = 0x42, .y = 0x81, .sp = 0xFD,
                    .pc = kProgramStart + 1, .status = expectedStatus,
                },
            });

            cpu_->step();
            EXPECT_EQ(cpu_->getRegPC(), kProgramStart + 1);
            EXPECT_EQ(cpu_->getRegX(), 0x42);
            EXPECT_EQ(cpu_->getStatus(), expectedStatus);
            cpu_->step();
            EXPECT_EQ(cpu_->getRegPC(), kProgramStart + 2);
            EXPECT_EQ(cpu_->getRegX(), 0x43);
        }
    }
}

TEST_F(CpuTest, CmpImmediateSetsCarryWhenAccumulatorIsGreaterOrEqual)
{
    runOpcodeTestCase({
        .name = "CMP #$2F",
        .opcode = { 0xC9, 0x2F },
        .preCpu = { .a = 0x30 },
        .postCpu = {
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry),
        },
    });
}

TEST_F(CpuTest, TaxTransfersAccumulatorToXAndSetsNegative)
{
    runOpcodeTestCase({
        .name = "TAX",
        .opcode = { 0xAA },
        .preCpu = { .a = 0x80 },
        .postCpu = {
            .x = 0x80,
            .pc = kProgramStart + 1,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kNegative),
        },
    });
}

TEST_F(CpuTest, TayTransfersAccumulatorToYAndSetsNegative)
{
    runOpcodeTestCase({
        .name = "TAY",
        .opcode = { 0xA8 },
        .preCpu = {
            .a = 0x80,
            .status = CPU::kUnused | CPU::kZero | CPU::kCarry,
        },
        .postCpu = {
            .a = 0x80,
            .y = 0x80,
            .pc = kProgramStart + 1,
            .status = CPU::kUnused | CPU::kNegative | CPU::kCarry,
        },
    });
}

TEST_F(CpuTest, TsxTransfersStackPointerToXAndSetsZero)
{
    runOpcodeTestCase({
        .name = "TSX",
        .opcode = { 0xBA },
        .preCpu = {
            .x = 0xFF,
            .sp = 0x00,
            .status = CPU::kUnused | CPU::kNegative | CPU::kInterruptDisable,
        },
        .postCpu = {
            .x = 0x00,
            .sp = 0x00,
            .pc = kProgramStart + 1,
            .status = CPU::kUnused | CPU::kZero | CPU::kInterruptDisable,
        },
    });
}

TEST_F(CpuTest, TxaTransfersXToAccumulatorAndClearsZeroAndNegative)
{
    runOpcodeTestCase({
        .name = "TXA",
        .opcode = { 0x8A },
        .preCpu = {
            .x = 0x7F,
            .status = CPU::kUnused | CPU::kZero | CPU::kNegative | CPU::kOverflow,
        },
        .postCpu = {
            .a = 0x7F,
            .x = 0x7F,
            .pc = kProgramStart + 1,
            .status = CPU::kUnused | CPU::kOverflow,
        },
    });
}

TEST_F(CpuTest, TyaTransfersYToAccumulatorAndSetsNegative)
{
    runOpcodeTestCase({
        .name = "TYA",
        .opcode = { 0x98 },
        .preCpu = {
            .y = 0xFF,
            .status = CPU::kUnused | CPU::kDecimal,
        },
        .postCpu = {
            .a = 0xFF,
            .y = 0xFF,
            .pc = kProgramStart + 1,
            .status = CPU::kUnused | CPU::kNegative | CPU::kDecimal,
        },
    });
}

TEST_F(CpuTest, TransferInstructionsTakeTwoCycles)
{
    setResetVector(kProgramStart);
    writeProgram(kProgramStart, { 0xA8, 0xBA, 0x8A, 0x98, 0x18 }); // TAY, TSX, TXA, TYA, CLC
    cpu_->reset();

    for (uint16_t offset = 1; offset <= 4; ++offset) {
        cpu_->step();
        ASSERT_EQ(cpu_->getRegPC(), kProgramStart + offset);

        cpu_->step();
        ASSERT_EQ(cpu_->getRegPC(), kProgramStart + offset);
    }

    cpu_->step();
    EXPECT_EQ(cpu_->getRegPC(), kProgramStart + 5);
}

TEST_F(CpuTest, JsrPushesReturnAddressAndUpdatesProgramCounter)
{
    runOpcodeTestCase({
        .name = "JSR $1234",
        .opcode = { 0x20, 0x34, 0x12 },
        .postCpu = { .sp = 0xFB, .pc = 0x1234 },
        .postMemory = {
            { .addr = 0x01FD, .value = static_cast<uint8_t>((kProgramStart + 2) >> 8) },
            { .addr = 0x01FC, .value = static_cast<uint8_t>((kProgramStart + 2) & 0x00FF) },
        },
    });
}

TEST_F(CpuTest, RtsRestoresReturnAddressFromStack)
{
    runOpcodeTestCase({
        .name = "RTS",
        .opcode = { 0x60 },
        .preCpu = { .sp = 0xFB },
        .preMemory = {
            { .addr = 0x01FC, .value = static_cast<uint8_t>((kProgramStart + 2) & 0x00FF) },
            { .addr = 0x01FD, .value = static_cast<uint8_t>((kProgramStart + 2) >> 8) },
        },
        .postCpu = { .sp = 0xFD, .pc = kProgramStart + 3 },
    });
}

TEST_F(CpuTest, EorImmediateXorsAccumulator)
{
    runOpcodeTestCase({
        .name = "EOR #$3C",
        .opcode = { 0x49, 0x3C },
        .preCpu = { .a = 0x3C },
        .postCpu = {
            .a = 0x00,
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, DecZeroPageDecrementsMemory)
{
    runOpcodeTestCase({
        .name = "DEC $20",
        .opcode = { 0xC6, 0x20 },
        .preMemory = { { .addr = 0x0020, .value = 0x00 } },
        .postCpu = {
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kNegative),
        },
        .postMemory = { { .addr = 0x0020, .value = 0xFF } },
    });
}

TEST_F(CpuTest, DexImplicitDecrementsXAndSetsZero)
{
    runOpcodeTestCase({
        .name = "DEX",
        .opcode = { 0xCA },
        .preCpu = { .x = 0x01 },
        .postCpu = {
            .x = 0x00,
            .pc = kProgramStart + 1,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero),
        },
    });
}

TEST_F(CpuTest, IncZeroPageIncrementsMemory)
{
    runOpcodeTestCase({
        .name = "INC $30",
        .opcode = { 0xE6, 0x30 },
        .preMemory = { { .addr = 0x0030, .value = 0x7F } },
        .postCpu = {
            .pc = kProgramStart + 2,
            .status = static_cast<uint8_t>(CPU::kUnused | CPU::kNegative),
        },
        .postMemory = { { .addr = 0x0030, .value = 0x80 } },
    });
}

TEST_F(CpuTest, RelativeBranchesUseTheirFlagAndConsumeCorrectCycles)
{
    const struct BranchOpcode
    {
        const char* name;
        uint8_t opcode;
        CPU::Status flag;
        bool branchWhenSet;
    } branches[] = {
        { "BPL", 0x10, CPU::kNegative, false },
        { "BMI", 0x30, CPU::kNegative, true },
        { "BVC", 0x50, CPU::kOverflow, false },
        { "BVS", 0x70, CPU::kOverflow, true },
        { "BCC", 0x90, CPU::kCarry, false },
        { "BCS", 0xB0, CPU::kCarry, true },
        { "BNE", 0xD0, CPU::kZero, false },
        { "BEQ", 0xF0, CPU::kZero, true },
    };

    const struct BranchCase
    {
        uint16_t start;
        uint8_t offset;
        bool taken;
        uint16_t next;
        int cycles;
    } cases[] = {
        { 0x00FC, 0x05, false, 0x00FE, 2 },
        { 0x00FF, 0x05, true, 0x0106, 3 },
        { 0x00FC, 0x05, true, 0x0103, 4 },
        { 0x0100, 0xFB, true, 0x00FD, 4 },
    };

    for (const auto& branch : branches) {
        SCOPED_TRACE(branch.name);
        for (const auto& branchCase : cases) {
            SCOPED_TRACE(testing::Message() << "start=" << branchCase.start
                                            << " taken=" << branchCase.taken);
            const bool flagSet = branchCase.taken == branch.branchWhenSet;
            const auto status = static_cast<uint8_t>(CPU::kUnused | CPU::kInterruptDisable |
                                                     (flagSet ? branch.flag : 0));
            setResetVector(branchCase.start);
            writeProgram(branchCase.start, { branch.opcode, branchCase.offset });
            writeProgram(branchCase.next, { 0xA9, 0x42 }); // LDA #$42
            cpu_->reset();
            cpu_->setStatus(status);

            for (int cycle = 0; cycle < branchCase.cycles; ++cycle) {
                cpu_->step();
                EXPECT_EQ(cpu_->getRegPC(), branchCase.next);
                EXPECT_EQ(cpu_->getRegA(), 0);
                EXPECT_EQ(cpu_->getStatus(), status);
            }

            cpu_->step();
            EXPECT_EQ(cpu_->getRegPC(), branchCase.next + 2);
            EXPECT_EQ(cpu_->getRegA(), 0x42);
        }
    }
}

TEST_F(CpuTest, BrkPushesStateAndJumpsToIrqVector)
{
    setResetVector(kProgramStart);
    setIrqVector(0x9000);
    writeProgram(kProgramStart, { 0x00 });

    runOpcodeTestCase({
        .name = "BRK",
        .opcode = { 0x00 },
        .postCpu = { .sp = 0xFA, .pc = 0x9000 },
        .postMemory = {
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
            .postCpu = { .a = 0x42, .pc = kProgramStart + 2 },
        },
        {
            .name = "STA $0123",
            .opcode = { 0x8D, 0x23, 0x01 },
            .preCpu = { .a = 0x5A },
            .postCpu = { .pc = kProgramStart + 3 },
            .postMemory = { { .addr = 0x0123, .value = 0x5A } },
        },
    };

    for (const auto& testCase : cases) {
        runOpcodeTestCase(testCase);
    }
}

TEST_F(CpuTest, StxStoresXRegister)
{
    const auto status = static_cast<uint8_t>(CPU::kUnused | CPU::kCarry | CPU::kNegative);
    std::vector<OpcodeTestCase> cases = {
        {
            .name = "STX $20",
            .opcode = { 0x86, 0x20 },
            .preCpu = { .x = 0x42, .status = status },
            .postCpu = { .pc = kProgramStart + 2, .status = status },
            .postMemory = { { .addr = 0x0020, .value = 0x42 } },
        },
        {
            .name = "STX $20,Y",
            .opcode = { 0x96, 0x20 },
            .preCpu = { .x = 0xA5, .y = 0x03, .status = status },
            .postCpu = { .pc = kProgramStart + 2, .status = status },
            .postMemory = { { .addr = 0x0023, .value = 0xA5 } },
        },
        {
            .name = "STX $0345",
            .opcode = { 0x8E, 0x45, 0x03 },
            .preCpu = { .x = 0x7E, .status = status },
            .postCpu = { .pc = kProgramStart + 3, .status = status },
            .postMemory = { { .addr = 0x0345, .value = 0x7E } },
        },
    };

    for (const auto& testCase : cases) {
        runOpcodeTestCase(testCase);
    }
}

TEST_F(CpuTest, StyStoresYRegister)
{
    const auto status = static_cast<uint8_t>(CPU::kUnused | CPU::kZero | CPU::kOverflow);
    std::vector<OpcodeTestCase> cases = {
        {
            .name = "STY $30",
            .opcode = { 0x84, 0x30 },
            .preCpu = { .y = 0x24, .status = status },
            .postCpu = { .pc = kProgramStart + 2, .status = status },
            .postMemory = { { .addr = 0x0030, .value = 0x24 } },
        },
        {
            .name = "STY $30,X",
            .opcode = { 0x94, 0x30 },
            .preCpu = { .x = 0x04, .y = 0x5A, .status = status },
            .postCpu = { .pc = kProgramStart + 2, .status = status },
            .postMemory = { { .addr = 0x0034, .value = 0x5A } },
        },
        {
            .name = "STY $0456",
            .opcode = { 0x8C, 0x56, 0x04 },
            .preCpu = { .y = 0xC3, .status = status },
            .postCpu = { .pc = kProgramStart + 3, .status = status },
            .postMemory = { { .addr = 0x0456, .value = 0xC3 } },
        },
    };

    for (const auto& testCase : cases) {
        runOpcodeTestCase(testCase);
    }
}
