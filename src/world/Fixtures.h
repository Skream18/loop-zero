#pragma once
// Things fixed to the walls and ceiling. Each one is its own class deriving
// from PlacedObject, overriding only what it needs (polymorphism).
#include "world/SceneObject.h"

// Square LED ceiling panel. It is also a light source; one of them flickers.
class LightPanel : public PlacedObject {
public:
    LightPanel(Vector3 position, bool flickers, const TextureBank& textures);
    void Update(float dt) override;
    void Draw(Renderer& r) const override;
    void CollectLights(std::vector<PointLight>& out) const override;
    void SetPowered(Power line, bool on) override { if (line == Power::Lights) powered_ = on; }
    void SetGlitch(bool on) override { glitch_ = on; }

private:
    bool powered_ = true;
    bool glitch_ = false;
    bool flickers_;
    float time_ = 0.0f;
    float level_ = 1.0f;
};

class CeilingFan : public PlacedObject {
public:
    CeilingFan(Vector3 position, float rpm, const TextureBank& textures, const char* bladeMark = nullptr);
    void Update(float dt) override;
    void Draw(Renderer& r) const override;
    void SetPowered(Power line, bool on) override { if (line == Power::Fans) powered_ = on; }
    bool Stopped() const { return speed_ < 3.0f; }

private:
    const char* bladeMark_;   // tiny writing under one blade (a clue)
    bool powered_ = true;
    float speed_;             // current degrees per second (spins up / down)
    float degreesPerSecond_;
    float angle_ = 0.0f;
};

// Wall-mounted split air conditioner. Local +Z faces into the room.
class AirConditioner : public PlacedObject {
public:
    AirConditioner(Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;
    void SetPowered(Power line, bool on) override { if (line == Power::AC) powered_ = on; }

private:
    bool powered_ = true;
};

// Wall clock that shows the real time on your PC.
class WallClock : public PlacedObject {
public:
    WallClock(Vector3 position, float yawDeg, const TextureBank& textures);
    void Update(float dt) override;
    void Draw(Renderer& r) const override;

    // Show the loop's time instead of the PC clock.
    void SetTime(float minutesSinceMidnight);
    void Break() { broken_ = true; }
    void Repair() { broken_ = false; }
    bool IsBroken() const { return broken_; }
    Vector3 Centre() const { return {position_.x, position_.y, position_.z + 0.05f}; }

private:
    bool broken_ = false;
    float spin_ = 0.0f;
    bool external_ = false;
    void DrawHand(Renderer& r, float angleDeg, float length, float width, float depth, Color c) const;
    float hours_ = 0.0f, minutes_ = 0.0f, seconds_ = 0.0f;
};

// Pull-down projector screen showing the lecture slide.
class ProjectorScreen : public PlacedObject {
public:
    ProjectorScreen(Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;
    void CollectLights(std::vector<PointLight>& out) const override;
    void SetPowered(Power line, bool on) override { if (line == Power::Projector) powered_ = on; }
    void SetMessage(const char* text) { message_ = text; }

private:
    bool powered_ = true;
    const char* message_ = nullptr;
};

class Whiteboard : public PlacedObject {
public:
    Whiteboard(Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;
};

// Small wall-/ceiling details: power socket, fire alarm.
class SmallDetail : public PlacedObject {
public:
    enum class Kind { Socket, FireAlarm };
    SmallDetail(Kind kind, Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;

private:
    Kind kind_;
};
