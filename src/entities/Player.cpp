#include "entities/Player.h"

#include "raymath.h"

#include <cmath>

Player::Player(Vector3 feetPosition, float yawDeg) : feet_(feetPosition), yaw_(yawDeg * DEG2RAD)
{
    camera_.up = {0, 1, 0};
    camera_.fovy = 68.0f;
    camera_.projection = CAMERA_PERSPECTIVE;
    RefreshCamera();
}

void Player::Update(float dt, const std::vector<BoundingBox>& colliders, const BoundingBox& room)
{
    if (!input_ || !settings_) return;
    camera_.fovy = settings_->fov;
    if (IsCursorHidden()) {
        const Vector2 mouse = GetMouseDelta();
        yaw_ += mouse.x * 0.0022f * settings_->mouseSensitivity;
        pitch_ = Clamp(pitch_ - mouse.y * 0.0022f * settings_->mouseSensitivity * (settings_->invertY ? -1.0f : 1.0f), -1.45f, 1.45f);
    }

    Vector3 move{0, 0, 0};
    const Vector3 forward{std::sin(yaw_), 0, -std::cos(yaw_)};
    const Vector3 right{std::cos(yaw_), 0, std::sin(yaw_)};
    if (input_->Down(Action::Forward)) move = Vector3Add(move, forward);
    if (input_->Down(Action::Back)) move = Vector3Subtract(move, forward);
    if (input_->Down(Action::Right)) move = Vector3Add(move, right);
    if (input_->Down(Action::Left)) move = Vector3Subtract(move, right);

    const bool moving = Vector3Length(move) > 0.0f;
    moving_ = moving;
    if (moving) {
        const float speed = input_->Down(Action::Sprint) ? 4.2f : 2.2f;
        move = Vector3Scale(Vector3Normalize(move), speed * dt);
        // Move one axis at a time so we slide along obstacles instead of sticking.
        const Vector3 tryX{feet_.x + move.x, feet_.y, feet_.z};
        if (!Blocked(tryX, feet_, colliders, room)) feet_ = tryX;
        const Vector3 tryZ{feet_.x, feet_.y, feet_.z + move.z};
        if (!Blocked(tryZ, feet_, colliders, room)) feet_ = tryZ;
        bobTime_ += dt * (input_->Down(Action::Sprint) ? 11.0f : 8.0f);
    }
    RefreshCamera();
}

void Player::LookAt(Vector3 eye, Vector3 target)
{
    feet_ = {eye.x, 0.0f, eye.z};
    const Vector3 dir = Vector3Normalize(Vector3Subtract(target, eye));
    yaw_ = std::atan2(dir.x, -dir.z);
    pitch_ = std::asin(dir.y);
    camera_.position = eye;
    camera_.target = target;
}

void Player::Teleport(Vector3 feet, float yawDeg)
{
    feet_ = {feet.x, 0.0f, feet.z};
    yaw_ = yawDeg * DEG2RAD;
    RefreshCamera();
}

Vector3 Player::Forward() const
{
    return Vector3Normalize(Vector3Subtract(camera_.target, camera_.position));
}

// A box only blocks you if you were not already inside it, so you can
// always squeeze out of a seat row you started in.
bool Player::Blocked(Vector3 feet, Vector3 from, const std::vector<BoundingBox>& colliders, const BoundingBox& room) const
{
    auto inside = [](Vector3 p, const BoundingBox& b, float r) {
        return p.x > b.min.x - r && p.x < b.max.x + r && p.z > b.min.z - r && p.z < b.max.z + r;
    };
    if (feet.x < room.min.x + Radius || feet.x > room.max.x - Radius) return true;
    if (feet.z < room.min.z + Radius || feet.z > room.max.z - Radius) return true;
    for (const BoundingBox& b : colliders) {
        if (inside(feet, b, Radius) && !inside(from, b, Radius)) return true;
    }
    return false;
}

void Player::RefreshCamera()
{
    const float bob = std::sin(bobTime_) * 0.025f;
    camera_.position = {feet_.x, feet_.y + EyeHeight + bob, feet_.z};
    const Vector3 look{std::cos(pitch_) * std::sin(yaw_), std::sin(pitch_), -std::cos(pitch_) * std::cos(yaw_)};
    camera_.target = Vector3Add(camera_.position, look);
}
