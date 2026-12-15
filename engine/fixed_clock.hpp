#pragma once

#include <algorithm>
#include <cstdint>

namespace engine {

// Carry fractions of a tick rather than rounding 1/60 s to whole milliseconds.
class FixedClock {
    std::int64_t credit_ = 0;
public:
    static constexpr int hz = 60;

    int advance(std::int64_t elapsedNs) {
        constexpr std::int64_t second = 1'000'000'000;
        // Limit catch-up after a dragged window, debugger break or long stall.
        credit_ += std::clamp<std::int64_t>(elapsedNs, 0, second / 6) * hz;
        int ticks = static_cast<int>(credit_ / second);
        credit_ %= second;
        return ticks;
    }
};

} // namespace engine
