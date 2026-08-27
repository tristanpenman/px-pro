#pragma once

#include <chrono>
#include <cstdint>

class CPU;

/** Advances the emulated CPU according to elapsed wall-clock time. */
class Machine
{
public:
    using Clock = std::chrono::steady_clock;

    explicit Machine(CPU& cpu);

    void start(Clock::time_point now);
    void stop();
    void resetTiming();

    [[nodiscard]] std::int64_t update(Clock::time_point now);
    [[nodiscard]] std::int64_t runFor(std::chrono::nanoseconds elapsed);

private:
    static constexpr std::int64_t kCpuFrequency = 4'190'476;
    static constexpr std::int64_t kNanosecondsPerSecond = 1'000'000'000;
    static constexpr auto kMaximumElapsed = std::chrono::nanoseconds(100'000'000);

    CPU& cpu_;
    std::int64_t cpuTimeRemainder_ = 0;
    Clock::time_point lastUpdate_{};
    bool running_ = false;
};
