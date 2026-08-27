#include "machine.h"

#include <algorithm>

#include "cpu.h"

Machine::Machine(CPU& cpu)
    : cpu_(cpu)
{
}

void Machine::start(const Clock::time_point now)
{
    lastUpdate_ = now;
    running_ = true;
}

void Machine::stop()
{
    running_ = false;
}

void Machine::resetTiming()
{
    cpuTimeRemainder_ = 0;
    running_ = false;
}

std::int64_t Machine::update(const Clock::time_point now)
{
    if (!running_) {
        return 0;
    }

    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(now - lastUpdate_);
    lastUpdate_ = now;
    return runFor(elapsed);
}

std::int64_t Machine::runFor(const std::chrono::nanoseconds elapsed)
{
    // How much time has passed? We bound this to 100ms, so long UI operations don't cause huge
    // jumps in emulation time.
    const auto boundedElapsed = std::clamp(elapsed, std::chrono::nanoseconds::zero(), kMaximumElapsed);

    // Time elapsed is is nanoseconds, so number of cycles is calculated by multiplying with CPU frequency
    // and dividing by nanoseconds per second.
    cpuTimeRemainder_ += boundedElapsed.count() * kCpuFrequency;
    const std::int64_t cycles = cpuTimeRemainder_ / kNanosecondsPerSecond;

    // Keep the remainder for the next update cycle, to avoid losing fractional cycles.
    cpuTimeRemainder_ %= kNanosecondsPerSecond;

    // Execute the calculated number of CPU cycles. In theory, this could also advance the PPU,
    // but the current PPU implementation renders the display in a frame-by-frame manner.
    for (std::int64_t cycle = 0; cycle < cycles; ++cycle) {
        cpu_.step();
    }

    return cycles;
}
