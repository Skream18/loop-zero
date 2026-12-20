#include "roam/TimeOfDay.h"

#include "raymath.h"

#include <cmath>
#include <cstdio>

namespace {

struct Key {
    float h;
    Vector3 sun, sky, ground, fog, top, horizon;
};

// Light colours are linear intensities; sky colours are the final on-screen colours.
const Key kKeys[] = {
    {0.0f,  {0, 0, 0},          {0.07f, 0.09f, 0.16f}, {0.05f, 0.05f, 0.08f}, {0.03f, 0.04f, 0.08f}, {0.01f, 0.02f, 0.07f}, {0.04f, 0.06f, 0.13f}},
    {5.0f,  {0, 0, 0},          {0.09f, 0.11f, 0.20f}, {0.06f, 0.06f, 0.09f}, {0.08f, 0.09f, 0.16f}, {0.04f, 0.06f, 0.16f}, {0.16f, 0.14f, 0.22f}},
    {6.5f,  {1.7f, 1.0f, 0.55f}, {0.40f, 0.40f, 0.52f}, {0.25f, 0.20f, 0.16f}, {0.85f, 0.62f, 0.50f}, {0.28f, 0.42f, 0.72f}, {1.00f, 0.62f, 0.38f}},
    {9.0f,  {1.7f, 1.55f, 1.3f}, {0.46f, 0.52f, 0.64f}, {0.30f, 0.27f, 0.21f}, {0.70f, 0.76f, 0.84f}, {0.20f, 0.45f, 0.85f}, {0.72f, 0.82f, 0.92f}},
    {12.5f, {1.9f, 1.75f, 1.5f}, {0.50f, 0.56f, 0.68f}, {0.32f, 0.29f, 0.23f}, {0.74f, 0.80f, 0.88f}, {0.16f, 0.40f, 0.84f}, {0.70f, 0.82f, 0.94f}},
    {16.5f, {1.8f, 1.55f, 1.15f}, {0.46f, 0.52f, 0.64f}, {0.30f, 0.26f, 0.20f}, {0.78f, 0.76f, 0.74f}, {0.22f, 0.42f, 0.78f}, {0.86f, 0.82f, 0.78f}},
    {18.3f, {1.8f, 0.9f, 0.42f}, {0.40f, 0.38f, 0.52f}, {0.26f, 0.20f, 0.16f}, {0.90f, 0.62f, 0.45f}, {0.24f, 0.30f, 0.58f}, {1.00f, 0.50f, 0.28f}},
    {19.5f, {0.3f, 0.15f, 0.1f}, {0.16f, 0.15f, 0.28f}, {0.10f, 0.09f, 0.12f}, {0.30f, 0.22f, 0.30f}, {0.06f, 0.08f, 0.26f}, {0.46f, 0.26f, 0.34f}},
    {21.0f, {0, 0, 0},          {0.07f, 0.09f, 0.16f}, {0.05f, 0.05f, 0.08f}, {0.03f, 0.04f, 0.08f}, {0.01f, 0.02f, 0.07f}, {0.04f, 0.06f, 0.13f}},
    {24.0f, {0, 0, 0},          {0.07f, 0.09f, 0.16f}, {0.05f, 0.05f, 0.08f}, {0.03f, 0.04f, 0.08f}, {0.01f, 0.02f, 0.07f}, {0.04f, 0.06f, 0.13f}},
};
constexpr int kKeyCount = static_cast<int>(sizeof(kKeys) / sizeof(kKeys[0]));

Key Sample(float hour)
{
    int i = 0;
    while (i < kKeyCount - 2 && hour >= kKeys[i + 1].h) ++i;
    const Key& a = kKeys[i];
    const Key& b = kKeys[i + 1];
    const float t = Clamp((hour - a.h) / (b.h - a.h), 0.0f, 1.0f);
    const float s = t * t * (3.0f - 2.0f * t);
    Key k{};
    k.sun = Vector3Lerp(a.sun, b.sun, s);
    k.sky = Vector3Lerp(a.sky, b.sky, s);
    k.ground = Vector3Lerp(a.ground, b.ground, s);
    k.fog = Vector3Lerp(a.fog, b.fog, s);
    k.top = Vector3Lerp(a.top, b.top, s);
    k.horizon = Vector3Lerp(a.horizon, b.horizon, s);
    return k;
}

float Smooth(float e0, float e1, float x)
{
    const float t = Clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

} // namespace

void TimeOfDay::Update(float dt, float dayMinutes)
{
    hour_ += dt / (dayMinutes * 60.0f) * 24.0f;
    while (hour_ >= 24.0f) hour_ -= 24.0f;
}

void TimeOfDay::SetHour(float hour)
{
    hour_ = std::fmod(std::fmod(hour, 24.0f) + 24.0f, 24.0f);
}

std::string TimeOfDay::Text() const
{
    const int total = static_cast<int>(hour_ * 60.0f);
    int h = (total / 60) % 24;
    const int m = total % 60;
    const bool pm = h >= 12;
    h = h % 12;
    if (h == 0) h = 12;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d:%02d %s", h, m, pm ? "PM" : "AM");
    return buf;
}

Vector3 TimeOfDay::SunDir() const
{
    const float theta = (hour_ - 6.0f) / 12.0f * PI;
    return Vector3Normalize({std::cos(theta), std::sin(theta) * 0.95f, std::sin(theta) * 0.35f});
}

float TimeOfDay::Night() const
{
    return 1.0f - Smooth(-0.12f, 0.10f, SunDir().y);
}

Environment TimeOfDay::Env() const
{
    const Key k = Sample(hour_);
    const Vector3 sun = SunDir();
    const float day = Smooth(-0.06f, 0.16f, sun.y);
    const Vector3 moonColour{0.10f, 0.13f, 0.24f};

    Environment e;
    e.sunDir = day >= 0.5f ? sun : Vector3Negate(sun);   // the moon lights the night
    e.sunColor = Vector3Add(Vector3Scale(k.sun, day), Vector3Scale(moonColour, 1.0f - day));
    e.ambientSky = k.sky;
    e.ambientGround = k.ground;
    e.fogColor = k.fog;
    e.fogDensity = 0.000015f;
    e.ao = 0.0f;
    return e;
}

Vector3 TimeOfDay::SkyTop() const { return Sample(hour_).top; }
Vector3 TimeOfDay::SkyHorizon() const { return Sample(hour_).horizon; }
