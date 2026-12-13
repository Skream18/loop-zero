#include "loop/LoopClock.h"

#include <cstdio>

std::string LoopClock::Text() const
{
    const int total = static_cast<int>(MinutesSinceMidnight() * 60.0f);   // seconds
    const int h = total / 3600, m = (total / 60) % 60, s = total % 60;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", h > 12 ? h - 12 : h, m, s);
    return buf;
}
