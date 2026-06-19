#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

class SerialPort
{
public:
    SerialPort() = default;
    ~SerialPort();

    SerialPort(const SerialPort&) = delete;
    SerialPort& operator=(const SerialPort&) = delete;

    bool Open(const std::string &device, uint32_t baudRate, std::string &error);
    void Close();

    [[nodiscard]] bool IsOpen() const;

    bool Write(const std::string &data, std::string &error);
    bool ReadByte(uint8_t &value, std::chrono::milliseconds timeout, std::string &error);
    std::vector<uint8_t> ReadAvailable(std::chrono::milliseconds quietTimeout);

private:
#if defined(_WIN32)
    void *handle_ = nullptr;
#else
    int fd_ = -1;
#endif
};
