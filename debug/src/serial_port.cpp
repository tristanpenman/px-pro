#include "serial_port.h"

#include <cstring>
#include <sstream>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace {
#if defined(_WIN32)
    std::string LastErrorString()
    {
        const auto error = GetLastError();
        if (error == 0) {
            return "unknown error";
        }

        LPSTR message = nullptr;
        const auto size = FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            error,
            MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            reinterpret_cast<LPSTR>(&message),
            0,
            nullptr);

        std::string result = size > 0 ? std::string(message, size) : "unknown error";
        LocalFree(message);
        return result;
    }

    std::string NormalizeComPortName(const std::string &device)
    {
        if (device.rfind("\\\\.\\", 0) == 0) {
            return device;
        }

        if (device.rfind("COM", 0) == 0 && device.size() > 4) {
            return "\\\\.\\" + device;
        }

        return device;
    }
#else
    speed_t BaudToSpeed(const uint32_t baudRate)
    {
        switch (baudRate) {
            case 1200: return B1200;
            case 2400: return B2400;
            case 4800: return B4800;
            case 9600: return B9600;
            case 19200: return B19200;
            case 38400: return B38400;
            case 57600: return B57600;
            case 115200: return B115200;
            default: return B9600;
        }
    }
#endif
}

SerialPort::~SerialPort()
{
    Close();
}

bool SerialPort::Open(const std::string &device, const uint32_t baudRate, std::string &error)
{
    Close();

#if defined(_WIN32)
    const auto path = NormalizeComPortName(device);
    handle_ = CreateFileA(
        path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);

    if (handle_ == INVALID_HANDLE_VALUE) {
        handle_ = nullptr;
        error = "failed to open " + device + ": " + LastErrorString();
        return false;
    }

    DCB dcb = {};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(handle_, &dcb)) {
        error = "failed to read serial settings: " + LastErrorString();
        Close();
        return false;
    }

    dcb.BaudRate = baudRate;
    dcb.ByteSize = 8;
    dcb.Parity = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE;
    dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;

    if (!SetCommState(handle_, &dcb)) {
        error = "failed to configure serial settings: " + LastErrorString();
        Close();
        return false;
    }

    COMMTIMEOUTS timeouts = {};
    timeouts.ReadIntervalTimeout = MAXDWORD;
    timeouts.ReadTotalTimeoutConstant = 0;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 1000;
    timeouts.WriteTotalTimeoutMultiplier = 0;
    SetCommTimeouts(handle_, &timeouts);
    PurgeComm(handle_, PURGE_RXCLEAR | PURGE_TXCLEAR);
    return true;
#else
    fd_ = open(device.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd_ < 0) {
        error = "failed to open " + device + ": " + std::strerror(errno);
        return false;
    }

    termios tty = {};
    if (tcgetattr(fd_, &tty) != 0) {
        error = "failed to read serial settings: " + std::string(std::strerror(errno));
        Close();
        return false;
    }

    cfmakeraw(&tty);
    cfsetispeed(&tty, BaudToSpeed(baudRate));
    cfsetospeed(&tty, BaudToSpeed(baudRate));
    tty.c_cflag |= CLOCAL | CREAD;
    tty.c_cflag &= ~CRTSCTS;
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;

    if (tcsetattr(fd_, TCSANOW, &tty) != 0) {
        error = "failed to configure serial settings: " + std::string(std::strerror(errno));
        Close();
        return false;
    }

    tcflush(fd_, TCIOFLUSH);
    return true;
#endif
}

void SerialPort::Close()
{
#if defined(_WIN32)
    if (handle_ != nullptr) {
        CloseHandle(handle_);
        handle_ = nullptr;
    }
#else
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
#endif
}

bool SerialPort::IsOpen() const
{
#if defined(_WIN32)
    return handle_ != nullptr;
#else
    return fd_ >= 0;
#endif
}

bool SerialPort::Write(const std::string &data, std::string &error)
{
#if defined(_WIN32)
    DWORD written = 0;
    if (!WriteFile(handle_, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) || written != data.size()) {
        error = "serial write failed: " + LastErrorString();
        return false;
    }

    return true;
#else
    size_t total = 0;
    while (total < data.size()) {
        const auto result = write(fd_, data.data() + total, data.size() - total);
        if (result < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }

            error = "serial write failed: " + std::string(std::strerror(errno));
            return false;
        }

        total += static_cast<size_t>(result);
    }

    return true;
#endif
}

bool SerialPort::ReadByte(uint8_t &value, const std::chrono::milliseconds timeout, std::string &error)
{
#if defined(_WIN32)
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        DWORD readCount = 0;
        if (!ReadFile(handle_, &value, 1, &readCount, nullptr)) {
            error = "serial read failed: " + LastErrorString();
            return false;
        }

        if (readCount == 1) {
            return true;
        }

        Sleep(1);
    }

    return false;
#else
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(fd_, &readSet);

    timeval tv = {};
    tv.tv_sec = static_cast<long>(timeout.count() / 1000);
    tv.tv_usec = static_cast<long>((timeout.count() % 1000) * 1000);

    const auto result = select(fd_ + 1, &readSet, nullptr, nullptr, &tv);
    if (result < 0) {
        error = "serial read failed: " + std::string(std::strerror(errno));
        return false;
    }

    if (result == 0) {
        return false;
    }

    const auto readCount = read(fd_, &value, 1);
    if (readCount == 1) {
        return true;
    }

    if (readCount < 0) {
        error = "serial read failed: " + std::string(std::strerror(errno));
    }

    return false;
#endif
}

std::vector<uint8_t> SerialPort::ReadAvailable(const std::chrono::milliseconds quietTimeout)
{
    std::vector<uint8_t> bytes;
    std::string error;
    uint8_t value = 0;
    while (ReadByte(value, quietTimeout, error)) {
        bytes.push_back(value);
    }

    return bytes;
}
