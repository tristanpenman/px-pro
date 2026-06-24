#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace hw {

class Serial
{
public:
    Serial() = default;
    ~Serial();

    Serial(const Serial &) = delete;
    Serial &operator=(const Serial &) = delete;

    bool open(const std::string &device, uint32_t baudRate, std::string &error);
    void close();

    [[nodiscard]] bool isOpen() const;

    bool write(const std::string &data, std::string &error);
    bool readByte(uint8_t &value, std::chrono::milliseconds timeout, std::string &error);
    std::vector<uint8_t> readAvailable(std::chrono::milliseconds quietTimeout);

private:
#if defined(_WIN32)
    void *handle_ = nullptr;
#else
    int fd_ = -1;
#endif
};

}  // namespace hw
