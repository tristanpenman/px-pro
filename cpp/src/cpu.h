#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class Bus;

/**
* An implementation of the MOS 6502 CPU
*
* Heavily inspired by OneLoneCoder's olcNES project:
* https://github.com/OneLoneCoder/olcNES
*/
class CPU
{
public:
    explicit CPU(std::shared_ptr<Bus> bus);

    void reset();
    void step();

    enum Status {
        kCarry            = 1 << 0,
        kZero             = 1 << 1,
        kInterruptDisable = 1 << 2,
        kDecimal          = 1 << 3,
        kBreak            = 1 << 4,
        kUnused           = 1 << 5, // always set
        kOverflow         = 1 << 6,
        kNegative         = 1 << 7
    };

    [[nodiscard]] uint8_t getRegA() const
    {
        return a_;
    }

    [[nodiscard]] uint16_t getRegPC() const
    {
        return pc_;
    }

    [[nodiscard]] uint8_t getRegSP() const
    {
        return sp_;
    }

    [[nodiscard]] uint8_t getStatus() const
    {
        return status_;
    }

    [[nodiscard]] uint8_t getRegX() const
    {
        return x_;
    }

    [[nodiscard]] uint8_t getRegY() const
    {
        return y_;
    }

    //
    // Setters, primarily for testing purposes
    //

    void setRegA(const uint8_t a)
    {
        a_ = a;
    }

    void setRegSP(const uint8_t sp)
    {
        sp_ = sp;
    }

    void setRegX(const uint8_t x)
    {
        x_ = x;
    }

    void setRegY(const uint8_t y)
    {
        y_ = y;
    }

    void setStatus(const uint8_t status)
    {
        status_ = status;
    }

    void setStatusFlag(const Status flag, const bool value)
    {
        if (value) {
            status_ |= flag;
        } else {
            status_ &= ~flag;
        }
    }

public:
    using Microcode = uint8_t (CPU::*)();

    struct AddressingMode
    {
        constexpr AddressingMode() = default;

        [[nodiscard]] constexpr Microcode invoke() const
        {
            return method_;
        }

    private:
        explicit constexpr AddressingMode(const Microcode method)
            : method_(method)
        {
        }

        Microcode method_{};

        friend class CPU;
    };

    struct Operation
    {
        constexpr Operation() = default;
        [[nodiscard]] constexpr Microcode invoke() const
        {
            return method_;
        }

    private:
        explicit constexpr Operation(const Microcode method)
            : method_(method)
        {
        }

        Microcode method_{};

        friend class CPU;
    };

    template<Microcode Method>
    [[nodiscard]] static consteval AddressingMode addrMode()
    {
        static_assert(isAddressingMode(Method), "Method is not a CPU addressing mode");
        return AddressingMode(Method);
    }

    template<Microcode Method>
    [[nodiscard]] static consteval Operation op()
    {
        static_assert(isOperation(Method), "Method is not a CPU opcode implementation");
        return Operation(Method);
    }

private:
    // Addressing modes
    //
    // `IMP` - Implicit, <>
    // `IMM` - Immediate, <8-bit constant>
    // `ZP0` - Zero Page, <8-bit addr>
    // `ZPX` - Zero Page X, <8-bit addr + X>
    // `ZPY` - Zero Page Y, <8-bit addr + Y>
    // `REL` - Relative, <8-bit signed + PC + 2>
    // `ABS` - Absolute, <16-bit addr>
    // `ABX` - Absolute X, <16-bit addr + X>
    // `ABY` - Absolute Y, <16-bit addr + Y>
    // `IND` - Indirect <16-bit addr ptr>
    // `IZX` - Indexed indirect X, <8-bit table addr + X>
    // `IZY` - Indexed indirect Y, <8-bit table addr> + Y
    //
    uint8_t IMP(); uint8_t IMM();
    uint8_t ZP0(); uint8_t ZPX();
    uint8_t ZPY(); uint8_t REL();
    uint8_t ABS(); uint8_t ABX();
    uint8_t ABY(); uint8_t IND();
    uint8_t IZX(); uint8_t IZY();

    // Instructions
    //
    // See https://www.masswerk.at/6502/6502_instruction_set.html for details
    //
    uint8_t ADC(); uint8_t AND(); uint8_t ASL(); uint8_t BCC();
    uint8_t BCS(); uint8_t BEQ(); uint8_t BIT(); uint8_t BMI();
    uint8_t BNE(); uint8_t BPL(); uint8_t BRK(); uint8_t BVC();
    uint8_t BVS(); uint8_t CLC(); uint8_t CLD(); uint8_t CLI();
    uint8_t CLV(); uint8_t CMP(); uint8_t CPX(); uint8_t CPY();
    uint8_t DEC(); uint8_t DEX(); uint8_t DEY(); uint8_t EOR();
    uint8_t INC(); uint8_t INX(); uint8_t INY(); uint8_t JMP();
    uint8_t JSR(); uint8_t LDA(); uint8_t LDX(); uint8_t LDY();
    uint8_t LSR(); uint8_t NOP(); uint8_t ORA(); uint8_t PHA();
    uint8_t PHP(); uint8_t PLA(); uint8_t PLP(); uint8_t ROL();
    uint8_t ROR(); uint8_t RTI(); uint8_t RTS(); uint8_t SBC();
    uint8_t SEC(); uint8_t SED(); uint8_t SEI(); uint8_t STA();
    uint8_t STX(); uint8_t STY(); uint8_t TAX(); uint8_t TAY();
    uint8_t TSX(); uint8_t TXA(); uint8_t TXS(); uint8_t TYA();

    // TODO: Implement all instructions

    // All "unofficial" opcodes, functionally identical to a NOP
    uint8_t XXX();

    uint8_t fetch();

    static consteval bool isAddressingMode(const Microcode method)
    {
        return method == &CPU::IMP || method == &CPU::IMM ||
               method == &CPU::ZP0 || method == &CPU::ZPX ||
               method == &CPU::ZPY || method == &CPU::REL ||
               method == &CPU::ABS || method == &CPU::ABX ||
               method == &CPU::ABY || method == &CPU::IND ||
               method == &CPU::IZX || method == &CPU::IZY;
    }

    static consteval bool isOperation(const Microcode method)
    {
        return method == &CPU::ADC || method == &CPU::AND || method == &CPU::ASL || method == &CPU::BCC ||
               method == &CPU::BCS || method == &CPU::BEQ || method == &CPU::BIT || method == &CPU::BMI ||
               method == &CPU::BNE || method == &CPU::BPL || method == &CPU::BRK || method == &CPU::BVC ||
               method == &CPU::BVS || method == &CPU::CLC || method == &CPU::CLD || method == &CPU::CLI ||
               method == &CPU::CLV || method == &CPU::CMP || method == &CPU::CPX || method == &CPU::CPY ||
               method == &CPU::DEC || method == &CPU::DEX || method == &CPU::DEY || method == &CPU::EOR ||
               method == &CPU::INC || method == &CPU::INX || method == &CPU::INY || method == &CPU::JMP ||
               method == &CPU::JSR || method == &CPU::LDA || method == &CPU::LDX || method == &CPU::LDY ||
               method == &CPU::LSR || method == &CPU::NOP || method == &CPU::ORA || method == &CPU::PHA ||
               method == &CPU::PHP || method == &CPU::PLA || method == &CPU::PLP || method == &CPU::ROL ||
               method == &CPU::ROR || method == &CPU::RTI || method == &CPU::RTS || method == &CPU::SBC ||
               method == &CPU::SEC || method == &CPU::SED || method == &CPU::SEI || method == &CPU::STA ||
               method == &CPU::STX || method == &CPU::STY || method == &CPU::TAX || method == &CPU::TAY ||
               method == &CPU::TSX || method == &CPU::TXA || method == &CPU::TXS || method == &CPU::TYA ||
               method == &CPU::XXX;
    }

    struct Instruction
    {
        std::string name;
        Operation operate;
        AddressingMode addrMode;
        uint8_t cycles;
    };

    static std::vector<Instruction> lookup_;

    std::shared_ptr<Bus> bus_;

    // registers
    uint8_t a_{};
    uint8_t x_{};
    uint8_t y_{};
    uint8_t sp_{};
    uint16_t pc_{};
    uint8_t status_{};

    // current opcode
    uint8_t opcode_{};

    // number of cycles remaining
    uint8_t cycles_{};

    // addressing internals
    uint16_t addrAbs_ = 0x0000; // All used memory addresses end up in here
    uint16_t addrRel_ = 0x00;   // Represents absolute address following a branch
    uint8_t fetched_{};
};
