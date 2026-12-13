#pragma once
// In-game time for one loop: 11:00:00 -> 11:10:00.
// By default one game minute lasts one real minute (a 10-minute loop).
#include <string>

class LoopClock {
public:
    static constexpr float StartMinute = 11.0f * 60.0f;   // 11:00 in minutes after midnight
    static constexpr float LoopMinutes = 10.0f;

    explicit LoopClock(float realSecondsPerMinute = 60.0f) : secondsPerMinute_(realSecondsPerMinute) {}

    void Advance(float realSeconds, float speed = 1.0f) { elapsed_ += realSeconds * speed / secondsPerMinute_; }
    void Reset(float startAtMinute = 0.0f) { elapsed_ = startAtMinute; }

    float Elapsed() const { return elapsed_; }                       // minutes since 11:00
    bool Finished() const { return elapsed_ >= LoopMinutes; }
    float MinutesSinceMidnight() const { return StartMinute + (elapsed_ < LoopMinutes ? elapsed_ : LoopMinutes); }
    std::string Text() const;                                          // "11:04 AM"

private:
    float secondsPerMinute_;
    float elapsed_ = 0.0f;
};
