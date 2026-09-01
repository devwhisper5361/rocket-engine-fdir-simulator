// ChronoAliases.h
/**
 * @file ChronoAliases.h
 * @brief
 * @author Kiran Narayanaswamy <kiran.ns.mail@gmail.com>
 */

#ifndef CHRONO_ALIASES_H
#define CHRONO_ALIASES_H

#include <chrono>

namespace fdirsim::common {
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using DurationMs = std::chrono::milliseconds;
}

#endif