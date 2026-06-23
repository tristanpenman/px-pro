#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace hw::protocol
{
    std::string formatHexByte(uint8_t value);
    std::string formatHexWord(uint16_t value);

    std::optional<uint8_t> parseHexByte(const std::string &value);
    std::optional<uint16_t> parseHexWord(const std::string &value);

    std::string haltCommand();
    std::string runCommand();
    std::string stepCommand();
    std::string statusCommand();
    std::string programCounterCommand();
    std::string readMemoryCommand(uint16_t addr);
    std::string writeMemoryCommand(uint16_t addr, uint8_t value);
}
