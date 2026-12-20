#pragma once
// The campus clock: sun and moon positions, light colours and sky colours for
// every hour of a 24-hour day, interpolated smoothly between keyframes.
#include "core/LightingSystem.h"
#include "raylib.h"

#include <string>

class TimeOfDay {
public:
    explicit TimeOfDay(float startHour = 10.0f) : hour_(startHour) {}

    void Update(float dt, float dayMinutes);
    void SetHour(float hour);
    float Hour() const { return hour_; }
    std::string Text() const;               // "10:42 AM"

    Vector3 SunDir() const;                 // direction towards the sun (below the horizon at night)
    float Night() const;                    // 0 = full day, 1 = full night (lamps, stars follow this)
    Environment Env() const;                // light for the lit shader
    Vector3 SkyTop() const;
    Vector3 SkyHorizon() const;

private:
    float hour_;
};
