#include "world/Fixtures.h"

#include "world/RoomSpec.h"

#include <algorithm>
#include <cmath>
#include <ctime>

// ------------------------------------------------------------------ LightPanel
LightPanel::LightPanel(Vector3 position, bool flickers, const TextureBank& textures)
    : PlacedObject(position, 0.0f, textures), flickers_(flickers) {}

void LightPanel::Update(float dt)
{
    time_ += dt;
    level_ = powered_ ? 1.0f : 0.0f;
    if (!powered_) return;
    if (glitch_) {   // the room is breaking: every panel stutters
        level_ = (std::sin(time_ * 37.0f + position_.x * 3.0f) * std::sin(time_ * 11.0f + position_.z) > 0.1f) ? 1.0f : 0.1f;
        return;
    }
    if (!flickers_) return;
    // Mostly steady, with a short stutter every few seconds.
    const float cycle = std::fmod(time_, 6.5f);
    if (cycle > 5.6f) level_ = (std::sin(time_ * 60.0f) > 0.2f) ? 0.35f : 1.0f;
}

void LightPanel::Draw(Renderer& r) const
{
    r.Draw(Shape::Cube, Part({0, -0.012f, 0}, {0.64f, 0.024f, 0.64f}), room::TrimWhite);
    r.Draw(Shape::Quad, Part({0, -0.026f, 0}, {0.58f, 0.58f, 1}, {90, 0, 0}), {255, 249, 236, 255},
           Surface{nullptr, {1, 1}, level_ > 0.0f ? 1.0f : 0.0f, 0.2f + 2.4f * level_});
}

void LightPanel::CollectLights(std::vector<PointLight>& out) const
{
    if (level_ <= 0.0f) return;
    const float k = 2.4f * level_;
    out.push_back({{position_.x, position_.y - 0.25f, position_.z}, {1.0f * k, 0.90f * k, 0.74f * k}});
}

// ------------------------------------------------------------------ CeilingFan
CeilingFan::CeilingFan(Vector3 position, float rpm, const TextureBank& textures, const char* bladeMark)
    : PlacedObject(position, 0.0f, textures), bladeMark_(bladeMark), speed_(rpm * 6.0f), degreesPerSecond_(rpm * 6.0f) {}

void CeilingFan::Update(float dt)
{
    // Spins up / slowly coasts down when switched.
    const float goal = powered_ ? degreesPerSecond_ : 0.0f;
    speed_ += (goal - speed_) * std::min(1.0f, dt * (powered_ ? 0.8f : 0.45f));
    angle_ = std::fmod(angle_ + speed_ * dt, 360.0f);
}

void CeilingFan::Draw(Renderer& r) const
{
    const Color white{226, 224, 216, 255};
    // position_ is the ceiling mount point.
    r.Draw(Shape::Cylinder, Part({0, -0.06f, 0}, {0.07f, 0.06f, 0.07f}), white);
    r.Draw(Shape::Cylinder, Part({0, -0.38f, 0}, {0.016f, 0.32f, 0.016f}), white);
    r.Draw(Shape::Cylinder, Part({0, -0.5f, 0}, {0.11f, 0.13f, 0.11f}), white);
    r.Draw(Shape::Sphere, Part({0, -0.5f, 0}, {0.08f, 0.04f, 0.08f}), white);
    // Three blades, spinning.
    for (int i = 0; i < 3; ++i) {
        const float a = angle_ + 120.0f * static_cast<float>(i);
        r.Draw(Shape::Cube, Part({0, -0.43f, 0}, {0.18f, 0.012f, 0.04f}, {0, a, 0}), white);
        const float rad = a * DEG2RAD;
        r.Draw(Shape::Cube, Part({std::cos(rad) * 0.5f, -0.43f, -std::sin(rad) * 0.5f}, {0.72f, 0.008f, 0.12f}, {0, a, 4}),
               white);
        // Writing under the first blade: a blur while spinning, readable when stopped.
        if (i == 0 && bladeMark_ && speed_ < 60.0f) {
            r.Draw(Shape::Quad, Part({std::cos(rad) * 0.6f, -0.44f, -std::sin(rad) * 0.6f}, {0.34f, 0.14f, 1}, {90, a, 0}),
                   {200, 20, 20, 255}, Surface{&textures_.Label(bladeMark_), {1, 1}, 0.6f, 1.0f});
        }
    }
}

// -------------------------------------------------------------- AirConditioner
AirConditioner::AirConditioner(Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures) {}

void AirConditioner::Draw(Renderer& r) const
{
    const Color body{234, 231, 220, 255};
    r.Draw(Shape::Cube, Part({0, 0, 0.12f}, {0.98f, 0.3f, 0.23f}), body);
    r.Draw(Shape::Cube, Part({0, 0.03f, 0.236f}, {0.94f, 0.2f, 0.01f}), {242, 240, 232, 255});
    r.Draw(Shape::Cube, Part({0, -0.115f, 0.2f}, {0.86f, 0.04f, 0.07f}, {-30, 0, 0}), {120, 118, 112, 255});
    r.Draw(Shape::Cube, Part({0.36f, 0.08f, 0.242f}, {0.08f, 0.02f, 0.004f}), {150, 160, 170, 255});
    r.Draw(Shape::Sphere, Part({0.42f, 0.08f, 0.243f}, {0.006f, 0.006f, 0.003f}),
           powered_ ? Color{60, 230, 90, 255} : Color{60, 60, 60, 255}, Surface{nullptr, {1, 1}, powered_ ? 1.0f : 0.0f, 1.5f});
    // Drain pipe running down the wall.
    r.Draw(Shape::Cylinder, Part({-0.44f, -0.45f, 0.03f}, {0.014f, 0.3f, 0.014f}), body);
}

// ------------------------------------------------------------------- WallClock
WallClock::WallClock(Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures)
{
    Update(0.0f);
}

void WallClock::SetTime(float minutesSinceMidnight)
{
    external_ = true;
    const float totalSeconds = minutesSinceMidnight * 60.0f;
    seconds_ = std::fmod(totalSeconds, 60.0f);
    minutes_ = std::fmod(minutesSinceMidnight, 60.0f);
    hours_ = std::fmod(minutesSinceMidnight / 60.0f, 12.0f);
}

void WallClock::Update(float dt)
{
    spin_ += dt * 900.0f;
    if (external_) return;
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    seconds_ = static_cast<float>(local.tm_sec);
    minutes_ = local.tm_min + seconds_ / 60.0f;
    hours_ = (local.tm_hour % 12) + minutes_ / 60.0f;
}

void WallClock::DrawHand(Renderer& r, float angleDeg, float length, float width, float depth, Color c) const
{
    // Build the hand pointing up, spin it around the clock's centre, then place it.
    Matrix m = MatrixMultiply(MatrixScale(width, length, 0.006f), MatrixTranslate(0, length / 2 - 0.03f, 0));
    m = MatrixMultiply(m, MatrixRotateZ(-angleDeg * DEG2RAD));
    m = MatrixMultiply(m, MatrixTranslate(0, 0, depth));
    m = MatrixMultiply(m, xf::Pose(position_, yawDeg_));
    r.Draw(Shape::Cube, m, c);
}

void WallClock::Draw(Renderer& r) const
{
    // Rim (a short cylinder lying on its side) + printed face.
    r.Draw(Shape::Cylinder, Part({0, 0, 0}, {0.29f, 0.05f, 0.29f}, {90, 0, 0}), {74, 44, 30, 255});
    r.Draw(Shape::Quad, Part({0, 0, 0.051f}, {0.5f, 0.5f, 1}), WHITE, Surface{&textures_.ClockFace()});
    if (broken_) {
        // Smashed: cracked glass, hands spinning out of control.
        for (int i = 0; i < 6; ++i)
            r.Draw(Shape::Cube, Part({0.02f, 0.01f, 0.07f}, {0.004f, 0.4f, 0.002f}, {0, 0, 20.0f + 31.0f * i}), {60, 60, 60, 255});
        DrawHand(r, spin_ * 0.3f, 0.15f, 0.018f, 0.056f, {20, 20, 20, 255});
        DrawHand(r, -spin_, 0.22f, 0.012f, 0.062f, {20, 20, 20, 255});
        return;
    }
    DrawHand(r, hours_ * 30.0f, 0.15f, 0.018f, 0.056f, {20, 20, 20, 255});
    DrawHand(r, minutes_ * 6.0f, 0.22f, 0.012f, 0.062f, {20, 20, 20, 255});
    DrawHand(r, seconds_ * 6.0f, 0.23f, 0.004f, 0.068f, {190, 30, 30, 255});
}

// ------------------------------------------------------------- ProjectorScreen
ProjectorScreen::ProjectorScreen(Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures) {}

void ProjectorScreen::Draw(Renderer& r) const
{
    const float w = 3.0f, h = 1.75f;
    // Roller housing at the top, bottom weight bar, and the dark screen border.
    r.Draw(Shape::Cube, Part({0, h / 2 + 0.12f, 0.08f}, {w + 0.35f, 0.12f, 0.13f}), {236, 236, 234, 255});
    r.Draw(Shape::Quad, Part({0, 0.06f, 0.02f}, {w + 0.06f, h + 0.18f, 1}), {40, 40, 42, 255});
    if (powered_ && message_) {
        // Polymorphism: the projector shows a slide nobody made.
        r.Draw(Shape::Quad, Part({0, 0.0f, 0.025f}, {w, h, 1}), {20, 22, 30, 255}, Surface{nullptr, {1, 1}, 0.9f, 1.0f});
        r.Draw(Shape::Quad, Part({0, 0.0f, 0.027f}, {w * 0.9f, 0.3f, 1}), {120, 255, 160, 255},
               Surface{&textures_.Label(message_), {1, 1}, 1.0f, 1.3f});
    } else if (powered_) {
        r.Draw(Shape::Quad, Part({0, 0.0f, 0.025f}, {w, h, 1}), WHITE, Surface{&textures_.Slide(), {1, 1}, 0.85f, 1.15f});
    } else {
        // Projector off: a plain screen... with faint writing nobody noticed before.
        r.Draw(Shape::Quad, Part({0, 0.0f, 0.025f}, {w, h, 1}), {205, 205, 200, 255});
        r.Draw(Shape::Quad, Part({0.2f, -0.1f, 0.027f}, {1.9f, 0.32f, 1}, {0, 0, -3}), {120, 110, 110, 150},
               Surface{&textures_.Label("IT WATCHES FROM THE WALL")});
    }
    r.Draw(Shape::Cube, Part({0, -h / 2 - 0.03f, 0.03f}, {w + 0.08f, 0.04f, 0.03f}), {70, 70, 72, 255});
}

void ProjectorScreen::CollectLights(std::vector<PointLight>& out) const
{
    // Soft bluish spill from the bright slide.
    if (!powered_) return;
    out.push_back({ToWorld({0, 0, 0.9f}), {0.22f, 0.26f, 0.34f}});
}

// ------------------------------------------------------------------ Whiteboard
Whiteboard::Whiteboard(Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures) {}

void Whiteboard::Draw(Renderer& r) const
{
    const float w = 2.4f, h = 1.2f;
    const Color frame{70, 46, 34, 255};
    r.Draw(Shape::Cube, Part({0, 0, 0.01f}, {w + 0.1f, h + 0.1f, 0.02f}), frame, Surface{&textures_.Wood()});
    r.Draw(Shape::Quad, Part({0, 0, 0.022f}, {w, h, 1}), WHITE, Surface{&textures_.Whiteboard(), {1, 1}, 0.12f, 1.0f});
    r.Draw(Shape::Cube, Part({0, -h / 2 - 0.07f, 0.05f}, {w * 0.6f, 0.025f, 0.08f}), frame);
    r.Draw(Shape::Cube, Part({-0.3f, -h / 2 - 0.045f, 0.05f}, {0.13f, 0.02f, 0.02f}), {30, 60, 160, 255});
}

// ----------------------------------------------------------------- SmallDetail
SmallDetail::SmallDetail(Kind kind, Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures), kind_(kind) {}

void SmallDetail::Draw(Renderer& r) const
{
    if (kind_ == Kind::Socket) {
        r.Draw(Shape::Cube, Part({0, 0, 0.008f}, {0.14f, 0.09f, 0.016f}), {240, 238, 232, 255});
        r.Draw(Shape::Cube, Part({-0.03f, 0, 0.017f}, {0.03f, 0.03f, 0.002f}), {60, 60, 60, 255});
    } else {
        r.Draw(Shape::Cylinder, Part({0, -0.03f, 0}, {0.06f, 0.03f, 0.06f}), {236, 232, 226, 255});
        r.Draw(Shape::Sphere, Part({0, -0.032f, 0}, {0.022f, 0.012f, 0.022f}), {220, 30, 30, 255},
               Surface{nullptr, {1, 1}, 0.8f, 1.2f});
    }
}
