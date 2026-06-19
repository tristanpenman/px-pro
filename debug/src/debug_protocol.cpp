#include "debug_protocol.h"

#include <charconv>
#include <iomanip>
#include <sstream>

namespace {
    std::string StripHexPrefix(const std::string &value)
    {
        if (value.size() > 2 && value[0] == '0' && (value[1] == 'x' || value[1] == 'X')) {
            return value.substr(2);
        }

        return value;
    }

    template<typename T>
    std::optional<T> ParseHex(const std::string &value, const uint32_t maxValue)
    {
        const auto stripped = StripHexPrefix(value);
        if (stripped.empty()) {
            return std::nullopt;
        }

        uint32_t parsed = 0;
        const auto *begin = stripped.data();
        const auto *end = stripped.data() + stripped.size();
        const auto result = std::from_chars(begin, end, parsed, 16);
        if (result.ec != std::errc() || result.ptr != end || parsed > maxValue) {
            return std::nullopt;
        }

        return static_cast<T>(parsed);
    }
}

namespace DebugProtocol
{
    std::string FormatHexByte(const uint8_t value)
    {
        std::ostringstream out;
        out << std::uppercase << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(value);
        return out.str();
    }

    std::string FormatHexWord(const uint16_t value)
    {
        std::ostringstream out;
        out << std::uppercase << std::hex << std::setfill('0') << std::setw(4) << static_cast<int>(value);
        return out.str();
    }

    std::optional<uint8_t> ParseHexByte(const std::string &value)
    {
        return ParseHex<uint8_t>(value, 0xFF);
    }

    std::optional<uint16_t> ParseHexWord(const std::string &value)
    {
        return ParseHex<uint16_t>(value, 0xFFFF);
    }

    std::string HaltCommand()
    {
        return "h";
    }

    std::string RunCommand()
    {
        return "r";
    }

    std::string StepCommand()
    {
        return "s";
    }

    std::string StatusCommand()
    {
        return "p";
    }

    std::string ProgramCounterCommand()
    {
        return "c";
    }

    std::string ReadMemoryCommand(const uint16_t addr)
    {
        return "m " + FormatHexWord(addr);
    }

    std::string WriteMemoryCommand(const uint16_t addr, const uint8_t value)
    {
        return "w " + FormatHexWord(addr) + " " + FormatHexByte(value);
    }
}
