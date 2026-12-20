// Logging, with the mod's name in front.
#pragma once
#include <cstdarg>
#include <cstdio>
#include "host.h"

namespace game {

inline void logf(const char* fmt, ...) {
    char buf[512] = "ViceGarageBoats: ";
    constexpr int kName = 17;
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf + kName, sizeof(buf) - kName, fmt, a);
    va_end(a);
    host::log(buf);
}

}  // namespace game
