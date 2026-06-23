#include "protocol.h"

#include <charconv>
#include <iomanip>
#include <sstream>

namespace {
    std::string stripHexPrefix(const std::string &value)
    {
        if (value.size() > 2 && value[0] == '0' && (value[1] == 'x' || value[1] == 'X')) {
            return value.substr(2);
        }

        return value;
    }

    template<typename T>
    std::optional<T> parseHex(const std::string &value, const uint32_t maxValue)
    {
        const auto stripped = stripHexPrefix(value);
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

namespace hw::protocol
{
    std::string formatHexByte(const uint8_t value)
    {
        std::ostringstream out;
        out << std::uppercase << std::hex << std::setfill('0') << std::setw(2) << static_cast<int>(value);
        return out.str();
    }

    std::string formatHexWord(const uint16_t value)
    {
        std::ostringstream out;
        out << std::uppercase << std::hex << std::setfill('0') << std::setw(4) << static_cast<int>(value);
        return out.str();
    }

    std::optional<uint8_t> parseHexByte(const std::string &value)
    {
        return parseHex<uint8_t>(value, 0xFF);
    }

    std::optional<uint16_t> parseHexWord(const std::string &value)
    {
        return parseHex<uint16_t>(value, 0xFFFF);
    }

    std::string haltCommand()
    {
        return "h";
    }

    std::string runCommand()
    {
        return "r";
    }

    std::string stepCommand()
    {
        return "s";
    }

    std::string statusCommand()
    {
        return "p";
    }

    std::string programCounterCommand()
    {
        return "c";
    }

    std::string readMemoryCommand(const uint16_t addr)
    {
        return "m " + formatHexWord(addr);
    }

    std::string writeMemoryCommand(const uint16_t addr, const uint8_t value)
    {
        return "w " + formatHexWord(addr) + " " + formatHexByte(value);
    }
}
