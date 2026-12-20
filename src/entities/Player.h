#pragma once
// First-person player: mouse look, WASD walking, and sliding collision
// against furniture and walls.
#include "core/Settings.h"
#include "raylib.h"

#include <vector>

class Player {
public:
    Player(Vector3 feetPosition, float yawDeg);

    void SetControls(const InputMap* input, const Settings* settings) { input_ = input; settings_ = settings; }
    void Update(float dt, const std::vector<BoundingBox>& colliders, const BoundingBox& room);
    void LookAt(Vector3 eye, Vector3 target);
    void Teleport(Vector3 feet, float yawDeg);   // keeps the current pitch

    Vector3 GetFeet() const { return feet_; }
    float GetYawDeg() const { return yaw_ * RAD2DEG; }
    Vector3 Forward() const;
    bool Moving() const { return moving_; }

    const Camera3D& GetCamera() const { return camera_; }
    Vector3 GetEye() const { return camera_.position; }

private:
    bool Blocked(Vector3 feet, Vector3 from, const std::vector<BoundingBox>& colliders, const BoundingBox& room) const;
    void RefreshCamera();

    static constexpr float EyeHeight = 1.62f;
    static constexpr float Radius = 0.25f;

    Vector3 feet_;
    float yaw_;    // radians, 0 = looking down -Z
    float pitch_ = 0.0f;
    float bobTime_ = 0.0f;
    bool moving_ = false;
    const InputMap* input_ = nullptr;
    const Settings* settings_ = nullptr;
    Camera3D camera_{};
};
