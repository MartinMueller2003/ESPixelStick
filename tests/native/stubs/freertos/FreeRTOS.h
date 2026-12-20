#pragma once

#include <cstdint>

namespace FastTimerTestPort
{
inline uint32_t enterCalls = 0;
inline uint32_t exitCalls = 0;

inline void enter()
{
    ++enterCalls;
}

inline void exit()
{
    ++exitCalls;
}

inline void reset()
{
    enterCalls = 0;
    exitCalls = 0;
}

inline uint32_t enterCount()
{
    return enterCalls;
}

inline uint32_t exitCount()
{
    return exitCalls;
}
} // namespace FastTimerTestPort

struct portMUX_TYPE
{
    uint32_t value = 0;
};

#define portMUX_INITIALIZER_UNLOCKED {0}
#define portENTER_CRITICAL(lock) FastTimerTestPort::enter()
#define portEXIT_CRITICAL(lock) FastTimerTestPort::exit()
