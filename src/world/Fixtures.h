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

private:
    bool flickers_;
    float time_ = 0.0f;
    float level_ = 1.0f;
};

class CeilingFan : public PlacedObject {
public:
    CeilingFan(Vector3 position, float rpm, const TextureBank& textures);
    void Update(float dt) override;
    void Draw(Renderer& r) const override;

private:
    float degreesPerSecond_;
    float angle_ = 0.0f;
};

// Wall-mounted split air conditioner. Local +Z faces into the room.
class AirConditioner : public PlacedObject {
public:
    AirConditioner(Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;
};

// Wall clock that shows the real time on your PC.
class WallClock : public PlacedObject {
public:
    WallClock(Vector3 position, float yawDeg, const TextureBank& textures);
    void Update(float dt) override;
    void Draw(Renderer& r) const override;

    // Show the loop's time instead of the PC clock.
    void SetTime(float minutesSinceMidnight);

private:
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
