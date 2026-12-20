#pragma once
// The character you control outdoors, seen in third person: walking,
// sprinting, jumping, sitting, carrying and throwing. Physics and animation
// live here; the Roam mode decides what the buttons mean.
#include "actors/HumanoidBody.h"
#include "areas/AreaTypes.h"
#include "raylib.h"

#include <functional>
#include <vector>

struct AvatarInput {
    Vector2 move{0, 0};      // x = right, y = forward (relative to the camera)
    bool jump = false;
    bool sprint = false;
    bool aiming = false;     // face where the camera looks
    float boost = 1.0f;      // energy from food: faster sprint
    float camYaw = 0.0f;     // radians, 0 = looking down -Z
};

using GroundFn = std::function<float(float, float)>;

class Avatar {
public:
    explicit Avatar(const TextureBank& textures);

    void Place(Vector3 feet, float yawDeg);
    void Update(float dt, const AvatarInput& in, const std::vector<BoundingBox>& solid, const BoundingBox& bounds,
                const GroundFn& ground);
    void Draw(Renderer& r) const;
    void DrawShadow(Renderer& r) const;

    void Sit(const SitSpot& spot);
    void StandUp();
    void Ride(Vector3 seat, float yawDeg, float dt);   // sitting at the wheel
    bool Sitting() const { return sitting_; }

    // Carrying / throwing poses.
    void SetHolding(bool holding) { holding_ = holding; }
    void SetCharge(float charge) { charge_ = charge; }    // 0..1 wind-up
    void PlayThrow() { throwTime_ = 0.0f; }
    Vector3 HandPosition() const;

    Vector3 Feet() const { return feet_; }
    Vector3 Velocity() const { return vel_; }
    Vector3 Forward() const;
    float YawDeg() const { return yawDeg_; }               // 0 = facing -Z, + = turned left
    float Speed() const;
    bool Grounded() const { return grounded_; }
    bool TookStep();                                        // true once per footstep (for sound)

private:
    Pose BuildPose() const;
    Matrix Root() const;

    HumanoidBody body_;
    const TextureBank& textures_;
    Vector3 feet_{0, 0, 0};
    Vector3 vel_{0, 0, 0};
    float yawDeg_ = 0.0f;
    bool grounded_ = true;
    bool sitting_ = false;
    bool holding_ = false;
    float charge_ = 0.0f;
    float throwTime_ = 10.0f;   // seconds since the last throw
    float phase_ = 0.0f;        // walk cycle (radians)
    int lastStep_ = 0;
    float time_ = 0.0f;
    Pose pose_;
};

// Orbits behind the avatar with the mouse, pulls in when a wall is in the
// way, and moves over the shoulder while aiming.
class ThirdPersonCamera {
public:
    static constexpr float kFar = 4.2f;

    void Reset(float yawRad);
    void Rotate(Vector2 mouseDelta, float sensitivity, bool invertY);
    void Update(float dt, Vector3 feet, const std::vector<BoundingBox>& solid, float groundY, float ceilingY, bool aiming,
                float fov, float distance = kFar, float pivotHeight = 1.6f);
    void Inside(Vector3 eye, float fov);                 // first person, from the driver's seat
    void Turn(float radians) { yaw_ += radians; }
    void EaseTo(float yawRad, float pitchRad, float amount);
    void Shake(float strength) { shake_ = strength > shake_ ? strength : shake_; }

    const Camera3D& Camera() const { return camera_; }
    float Yaw() const { return yaw_; }
    Vector3 Forward() const;

private:
    static constexpr float kAim = 2.1f;

    float yaw_ = 0.0f;
    float pitch_ = -0.18f;
    float dist_ = kFar;
    float shoulder_ = 0.0f;
    float shake_ = 0.0f, shakeTime_ = 0.0f;
    float fov_ = 68.0f;
    Camera3D camera_{};
};
