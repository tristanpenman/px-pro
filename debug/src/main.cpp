#include <chrono>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "debug_protocol.h"
#include "serial_port.h"

namespace {
    constexpr uint32_t kDefaultBaud = 9600;
    constexpr uint16_t kDefaultLoadAddress = 0x8000;
    constexpr auto kResponseTimeout = std::chrono::milliseconds(1000);

    struct Options
    {
        std::string port;
        uint32_t baudRate = kDefaultBaud;
        std::string romPath;
        uint16_t loadAddress = kDefaultLoadAddress;
        bool runAfterLoad = false;
        bool showHelp = false;
    };

    void PrintUsage()
    {
        std::cout << "Usage: px-debug --port <serial-device> [--baud 9600] [--rom file] [--load-address 8000] [--run]\n"
                  << "\n"
                  << "Examples:\n"
                  << "  px-debug --port /dev/ttyUSB1\n"
                  << "  px-debug --port COM4 --rom game.bin --load-address 8000 --run\n";
    }

    std::vector<std::string> Split(const std::string &line)
    {
        std::istringstream in(line);
        std::vector<std::string> args;
        std::string arg;
        while (in >> arg) {
            args.push_back(arg);
        }

        return args;
    }

    std::optional<uint32_t> ParseDecimal(const std::string &value)
    {
        uint32_t parsed = 0;
        for (const auto ch : value) {
            if (!std::isdigit(static_cast<unsigned char>(ch))) {
                return std::nullopt;
            }

            parsed = (parsed * 10) + static_cast<uint32_t>(ch - '0');
        }

        return parsed;
    }

    bool ParseOptions(const int argc, char *argv[], Options &options)
    {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if ((arg == "--port" || arg == "-p") && i + 1 < argc) {
                options.port = argv[++i];
            } else if ((arg == "--baud" || arg == "-b") && i + 1 < argc) {
                const auto baud = ParseDecimal(argv[++i]);
                if (!baud.has_value()) {
                    std::cerr << "Invalid baud rate\n";
                    return false;
                }

                options.baudRate = *baud;
            } else if (arg == "--rom" && i + 1 < argc) {
                options.romPath = argv[++i];
            } else if (arg == "--load-address" && i + 1 < argc) {
                const auto addr = DebugProtocol::ParseHexWord(argv[++i]);
                if (!addr.has_value()) {
                    std::cerr << "Invalid load address\n";
                    return false;
                }

                options.loadAddress = *addr;
            } else if (arg == "--run") {
                options.runAfterLoad = true;
            } else if (arg == "--help" || arg == "-h") {
                options.showHelp = true;
                return true;
            } else {
                std::cerr << "Unknown argument: " << arg << "\n";
                return false;
            }
        }

        if (options.showHelp) {
            return true;
        }

        if (options.port.empty()) {
            std::cerr << "Missing --port\n";
            return false;
        }

        return true;
    }

    std::string BytesToPrintable(const std::vector<uint8_t> &bytes)
    {
        std::string result;
        for (const auto byte : bytes) {
            if (std::isprint(byte)) {
                result.push_back(static_cast<char>(byte));
            } else {
                result += "\\x" + DebugProtocol::FormatHexByte(byte);
            }
        }

        return result;
    }

    bool SendCommand(SerialPort &serial, const std::string &command)
    {
        std::string error;
        if (!serial.Write(command, error)) {
            std::cerr << error << "\n";
            return false;
        }

        return true;
    }

    std::optional<std::string> ReadResponse(SerialPort &serial, const size_t length)
    {
        std::string response;
        std::string error;
        for (size_t i = 0; i < length; ++i) {
            uint8_t value = 0;
            if (!serial.ReadByte(value, kResponseTimeout, error)) {
                if (!error.empty()) {
                    std::cerr << error << "\n";
                } else {
                    std::cerr << "Timed out waiting for device response\n";
                }

                return std::nullopt;
            }

            response.push_back(static_cast<char>(value));
        }

        return response;
    }

    bool ExpectAck(SerialPort &serial, const std::string &command, const char ack)
    {
        serial.ReadAvailable(std::chrono::milliseconds(5));
        if (!SendCommand(serial, command)) {
            return false;
        }

        const auto response = ReadResponse(serial, 1);
        if (!response.has_value()) {
            return false;
        }

        if ((*response)[0] != ack) {
            std::cerr << "Unexpected response: " << BytesToPrintable({ static_cast<uint8_t>((*response)[0]) }) << "\n";
            return false;
        }

        return true;
    }

    std::optional<uint8_t> ReadMemoryByte(SerialPort &serial, const uint16_t addr)
    {
        serial.ReadAvailable(std::chrono::milliseconds(5));
        if (!SendCommand(serial, DebugProtocol::ReadMemoryCommand(addr))) {
            return std::nullopt;
        }

        const auto response = ReadResponse(serial, 2);
        if (!response.has_value()) {
            return std::nullopt;
        }

        const auto value = DebugProtocol::ParseHexByte(*response);
        if (!value.has_value()) {
            std::cerr << "Unexpected memory response: " << *response << "\n";
            return std::nullopt;
        }

        return *value;
    }

    bool WriteMemoryByte(SerialPort &serial, const uint16_t addr, const uint8_t value)
    {
        return ExpectAck(serial, DebugProtocol::WriteMemoryCommand(addr, value), 'W');
    }

    bool DumpMemory(SerialPort &serial, const uint16_t start, const uint16_t count)
    {
        for (uint32_t offset = 0; offset < count; offset += 16) {
            const auto lineAddr = static_cast<uint16_t>(start + offset);
            std::cout << DebugProtocol::FormatHexWord(lineAddr) << ": ";

            const auto lineCount = std::min<uint32_t>(16, count - offset);
            for (uint32_t i = 0; i < lineCount; ++i) {
                const auto value = ReadMemoryByte(serial, static_cast<uint16_t>(lineAddr + i));
                if (!value.has_value()) {
                    return false;
                }

                std::cout << DebugProtocol::FormatHexByte(*value);
                if (i + 1 < lineCount) {
                    std::cout << " ";
                }
            }

            std::cout << "\n";
        }

        return true;
    }

    std::optional<std::vector<uint8_t>> ReadFile(const std::string &path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            std::cerr << "Unable to open " << path << "\n";
            return std::nullopt;
        }

        return std::vector<uint8_t>(
            std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>());
    }

    bool LoadFile(SerialPort &serial, const std::string &path, const uint16_t addr)
    {
        const auto bytes = ReadFile(path);
        if (!bytes.has_value()) {
            return false;
        }

        if (bytes->empty()) {
            std::cerr << "File is empty\n";
            return false;
        }

        if (bytes->size() > 0x10000u - addr) {
            std::cerr << "File does not fit at $" << DebugProtocol::FormatHexWord(addr) << "\n";
            return false;
        }

        if (!ExpectAck(serial, DebugProtocol::HaltCommand(), 'H')) {
            return false;
        }

        for (size_t i = 0; i < bytes->size(); ++i) {
            if (!WriteMemoryByte(serial, static_cast<uint16_t>(addr + i), (*bytes)[i])) {
                return false;
            }

            if ((i + 1) % 256 == 0 || i + 1 == bytes->size()) {
                std::cout << "\rLoaded " << (i + 1) << "/" << bytes->size() << " bytes" << std::flush;
            }
        }

        std::cout << "\n";
        return true;
    }

    void PrintHelp()
    {
        std::cout << "Commands:\n"
                  << "  help                       Show this help\n"
                  << "  halt | h                   Halt the CPU\n"
                  << "  run | resume | r           Run the CPU\n"
                  << "  step | s                   Single-step the CPU\n"
                  << "  status | p                 Read CPU status register\n"
                  << "  pc | c                     Read program counter\n"
                  << "  read | m <addr> [count]    Read memory, count defaults to 1\n"
                  << "  write | w <addr> <byte>    Write memory byte\n"
                  << "  load <path> [addr]         Load a binary file, default addr is 8000\n"
                  << "  loadrun <path> [addr]      Load a binary file, then run\n"
                  << "  quit | exit                Leave the debugger\n";
    }

    bool HandleLine(SerialPort &serial, const std::vector<std::string> &args)
    {
        const auto &cmd = args[0];

        if (cmd == "help" || cmd == "?") {
            PrintHelp();
        } else if (cmd == "halt" || cmd == "h") {
            if (ExpectAck(serial, DebugProtocol::HaltCommand(), 'H')) {
                std::cout << "CPU halted\n";
            }
        } else if (cmd == "run" || cmd == "resume" || cmd == "r") {
            if (ExpectAck(serial, DebugProtocol::RunCommand(), 'R')) {
                std::cout << "CPU running\n";
            }
        } else if (cmd == "step" || cmd == "s") {
            if (ExpectAck(serial, DebugProtocol::StepCommand(), 'S')) {
                std::cout << "Stepped one instruction\n";
            }
        } else if (cmd == "status" || cmd == "p") {
            serial.ReadAvailable(std::chrono::milliseconds(5));
            if (SendCommand(serial, DebugProtocol::StatusCommand())) {
                const auto response = ReadResponse(serial, 2);
                if (response.has_value()) {
                    std::cout << "P=$" << *response << "\n";
                }
            }
        } else if (cmd == "pc" || cmd == "c") {
            serial.ReadAvailable(std::chrono::milliseconds(5));
            if (SendCommand(serial, DebugProtocol::ProgramCounterCommand())) {
                const auto response = ReadResponse(serial, 4);
                if (response.has_value()) {
                    std::cout << "PC=$" << *response << "\n";
                }
            }
        } else if (cmd == "read" || cmd == "m") {
            if (args.size() < 2 || args.size() > 3) {
                std::cerr << "Usage: read <addr> [count]\n";
                return true;
            }

            const auto addr = DebugProtocol::ParseHexWord(args[1]);
            const auto count = args.size() == 3 ? DebugProtocol::ParseHexWord(args[2]) : std::optional<uint16_t>(1);
            if (!addr.has_value() || !count.has_value() || *count == 0) {
                std::cerr << "Invalid address or count\n";
                return true;
            }

            DumpMemory(serial, *addr, *count);
        } else if (cmd == "write" || cmd == "w") {
            if (args.size() != 3) {
                std::cerr << "Usage: write <addr> <byte>\n";
                return true;
            }

            const auto addr = DebugProtocol::ParseHexWord(args[1]);
            const auto value = DebugProtocol::ParseHexByte(args[2]);
            if (!addr.has_value() || !value.has_value()) {
                std::cerr << "Invalid address or byte\n";
                return true;
            }

            if (WriteMemoryByte(serial, *addr, *value)) {
                std::cout << "Wrote $" << DebugProtocol::FormatHexByte(*value)
                          << " to $" << DebugProtocol::FormatHexWord(*addr) << "\n";
            }
        } else if (cmd == "load" || cmd == "loadrun") {
            if (args.size() < 2 || args.size() > 3) {
                std::cerr << "Usage: " << cmd << " <path> [addr]\n";
                return true;
            }

            const auto addr = args.size() == 3 ? DebugProtocol::ParseHexWord(args[2]) : std::optional<uint16_t>(kDefaultLoadAddress);
            if (!addr.has_value()) {
                std::cerr << "Invalid load address\n";
                return true;
            }

            if (LoadFile(serial, args[1], *addr) && cmd == "loadrun") {
                ExpectAck(serial, DebugProtocol::RunCommand(), 'R');
            }
        } else if (cmd == "quit" || cmd == "exit") {
            return false;
        } else {
            std::cerr << "Unknown command. Type 'help' for commands.\n";
        }

        return true;
    }
}

int main(const int argc, char *argv[])
{
    Options options;
    if (!ParseOptions(argc, argv, options)) {
        PrintUsage();
        return 1;
    }

    if (options.showHelp) {
        PrintUsage();
        return 0;
    }

    SerialPort serial;
    std::string error;
    if (!serial.Open(options.port, options.baudRate, error)) {
        std::cerr << error << "\n";
        return 1;
    }

    std::cout << "Connected to " << options.port << " at " << options.baudRate << " baud\n";
    const auto banner = serial.ReadAvailable(std::chrono::milliseconds(250));
    if (!banner.empty()) {
        std::cout << "Device: " << BytesToPrintable(banner) << "\n";
    }

    if (!options.romPath.empty()) {
        if (!LoadFile(serial, options.romPath, options.loadAddress)) {
            return 1;
        }

        if (options.runAfterLoad && !ExpectAck(serial, DebugProtocol::RunCommand(), 'R')) {
            return 1;
        }
    }

    PrintHelp();
    std::string line;
    while (std::cout << "px-debug> " && std::getline(std::cin, line)) {
        const auto args = Split(line);
        if (args.empty()) {
            continue;
        }

        if (!HandleLine(serial, args)) {
            break;
        }
    }

    return 0;
}
