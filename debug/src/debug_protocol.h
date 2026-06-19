#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace DebugProtocol
{
    std::string FormatHexByte(uint8_t value);
    std::string FormatHexWord(uint16_t value);

    std::optional<uint8_t> ParseHexByte(const std::string &value);
    std::optional<uint16_t> ParseHexWord(const std::string &value);

    std::string HaltCommand();
    std::string RunCommand();
    std::string StepCommand();
    std::string StatusCommand();
    std::string ProgramCounterCommand();
    std::string ReadMemoryCommand(uint16_t addr);
    std::string WriteMemoryCommand(uint16_t addr, uint8_t value);
}
