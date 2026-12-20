#include "roam/Avatar.h"

#include "core/Transform.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kRadius = 0.3f;
constexpr float kWalk = 2.3f;
constexpr float kSprint = 5.4f;
constexpr float kGravity = 14.5f;
constexpr float kJump = 5.3f;
constexpr float kStepUp = 0.45f;   // climb onto things this low without jumping

Appearance PlayerLook()
{
    Appearance a;
    a.skin = {190, 146, 116, 255};
    a.hair = HairStyle::Curly;
    a.hairColor = {34, 26, 22, 255};
    a.top = Top::ButtonShirt;
    a.sleeves = Sleeves::Rolled;
    a.shirt = {38, 128, 140, 255};
    a.trim = a.shirt;
    a.pants = {44, 56, 88, 255};
    a.shoes = {236, 236, 232, 255};
    a.belt = true;
    return a;
}

bool Overlaps(Vector3 p, const BoundingBox& b, float r)
{
    return p.x > b.min.x - r && p.x < b.max.x + r && p.z > b.min.z - r && p.z < b.max.z + r;
}

float ShortestTurn(float from, float to) { return std::remainder(to - from, 360.0f); }

} // namespace

Avatar::Avatar(const TextureBank& textures) : body_(PlayerLook(), textures), textures_(textures) {}

Matrix Avatar::Root() const { return xf::Pose(feet_, yawDeg_); }

Vector3 Avatar::Forward() const
{
    const float a = yawDeg_ * DEG2RAD;
    return {-std::sin(a), 0.0f, -std::cos(a)};
}

float Avatar::Speed() const { return std::sqrt(vel_.x * vel_.x + vel_.z * vel_.z); }

void Avatar::Place(Vector3 feet, float yawDeg)
{
    feet_ = feet;
    yawDeg_ = yawDeg;
    vel_ = {0, 0, 0};
    grounded_ = true;
    sitting_ = false;
    holding_ = false;
    charge_ = 0.0f;
    pose_ = Pose::Standing();
}

void Avatar::Sit(const SitSpot& spot)
{
    sitting_ = true;
    feet_ = spot.pos;
    yawDeg_ = spot.yawDeg;
    vel_ = {0, 0, 0};
    grounded_ = true;
}

void Avatar::Ride(Vector3 seat, float yawDeg, float dt)
{
    time_ += dt;
    feet_ = seat;
    yawDeg_ = yawDeg;
    vel_ = {0, 0, 0};
    grounded_ = true;
    Pose p = Pose::Seated();
    p.arm[0] = p.arm[1] = {62.0f, 2.0f, 6.0f, 24.0f};   // hands on the wheel
    pose_ = p;
}

void Avatar::StandUp()
{
    if (!sitting_) return;
    sitting_ = false;
    feet_ = Vector3Add(feet_, Vector3Scale(Forward(), 0.6f));
}

void Avatar::Update(float dt, const AvatarInput& in, const std::vector<BoundingBox>& solid, const BoundingBox& bounds,
                    const GroundFn& ground)
{
    time_ += dt;
    throwTime_ += dt;
    if (sitting_) {
        pose_ = Pose::Lerp(pose_, BuildPose(), 1.0f - std::exp(-9.0f * dt));
        return;
    }

    // Wanted velocity, relative to where the camera looks.
    const Vector3 f{std::sin(in.camYaw), 0, -std::cos(in.camYaw)}, r{std::cos(in.camYaw), 0, std::sin(in.camYaw)};
    Vector3 wish = Vector3Add(Vector3Scale(f, in.move.y), Vector3Scale(r, in.move.x));
    const float len = Vector3Length(wish);
    if (len > 1.0f) wish = Vector3Scale(wish, 1.0f / len);
    const float top = in.aiming ? kWalk * 0.7f : (in.sprint ? kSprint * in.boost : kWalk);
    const float accel = (grounded_ ? 24.0f : 7.0f) * dt;
    const Vector3 change{wish.x * top - vel_.x, 0, wish.z * top - vel_.z};
    const float need = Vector3Length(change);
    if (need > 0.0f) {
        const Vector3 step = Vector3Scale(change, std::min(1.0f, accel / need));
        vel_.x += step.x;
        vel_.z += step.z;
    }

    // Walls: one axis at a time, so you slide along them. Low things can be
    // stepped or jumped onto.
    auto blocked = [&](Vector3 to) {
        if (to.x < bounds.min.x + kRadius || to.x > bounds.max.x - kRadius) return true;
        if (to.z < bounds.min.z + kRadius || to.z > bounds.max.z - kRadius) return true;
        for (const BoundingBox& b : solid) {
            if (feet_.y > b.max.y - kStepUp || feet_.y + 1.75f < b.min.y) continue;
            if (Overlaps(to, b, kRadius) && !Overlaps(feet_, b, kRadius)) return true;
        }
        return false;
    };
    const Vector3 toX{feet_.x + vel_.x * dt, feet_.y, feet_.z};
    if (blocked(toX)) vel_.x = 0; else feet_ = toX;
    const Vector3 toZ{feet_.x, feet_.y, feet_.z + vel_.z * dt};
    if (blocked(toZ)) vel_.z = 0; else feet_ = toZ;

    // Height: the ground, or the top of whatever we stand on.
    float floor = ground(feet_.x, feet_.z);
    for (const BoundingBox& b : solid)
        if (Overlaps(feet_, b, 0.1f) && b.max.y <= feet_.y + kStepUp) floor = std::max(floor, b.max.y);
    if (in.jump && grounded_) {
        vel_.y = kJump;
        grounded_ = false;
    }
    vel_.y -= kGravity * dt;
    feet_.y += vel_.y * dt;
    if (feet_.y <= floor) {
        feet_.y = floor;
        vel_.y = 0;
        grounded_ = true;
    } else if (feet_.y > floor + 0.08f) {
        grounded_ = false;
    }

    // Turn towards where we go (or where we aim).
    const float speed = Speed();
    if (in.aiming || speed > 0.3f) {
        const float want = in.aiming ? -in.camYaw * RAD2DEG : std::atan2(-vel_.x, -vel_.z) * RAD2DEG;
        yawDeg_ += ShortestTurn(yawDeg_, want) * std::min(1.0f, dt * 11.0f);
    }
    if (grounded_ && speed > 0.2f) phase_ += dt * (3.6f + speed * 1.4f);

    pose_ = Pose::Lerp(pose_, BuildPose(), 1.0f - std::exp(-14.0f * dt));
}

Pose Avatar::BuildPose() const
{
    if (sitting_) {
        Pose p = Pose::Seated();
        p.headYaw = std::sin(time_ * 0.4f) * 14.0f;
        return p;
    }
    Pose p = Pose::Standing();
    const float speed = Speed();
    if (!grounded_) {
        p.leg[0] = {38.0f, 4.0f, -55.0f};
        p.leg[1] = {10.0f, 4.0f, -35.0f};
        p.arm[0] = {35.0f, 35.0f, 0.0f, 35.0f};
        p.arm[1] = {35.0f, 35.0f, 0.0f, 35.0f};
        p.spinePitch = -6.0f;
    } else if (speed > 0.2f) {
        const float run = Clamp((speed - kWalk) / (kSprint - kWalk), 0.0f, 1.0f);
        const float amount = Clamp(speed / 1.5f, 0.3f, 1.0f);
        const float s = std::sin(phase_), lift = std::sin(phase_ + 1.2f);
        const float leg = Lerp(25.0f, 44.0f, run) * amount, knee = Lerp(40.0f, 80.0f, run) * amount;
        p.leg[0] = {leg * s, 2.0f, -std::max(0.0f, knee * lift) - 5.0f};
        p.leg[1] = {-leg * s, 2.0f, -std::max(0.0f, -knee * lift) - 5.0f};
        const float arm = Lerp(18.0f, 42.0f, run) * amount, elbow = Lerp(18.0f, 80.0f, run);
        p.arm[0] = {-arm * s, 6.0f, 0.0f, elbow};
        p.arm[1] = {arm * s, 6.0f, 0.0f, elbow};
        p.spinePitch = Lerp(-3.0f, -12.0f, run);
        p.torsoYaw = s * Lerp(4.0f, 9.0f, run);
        p.pelvisY -= 0.02f * std::fabs(std::cos(phase_)) * amount;
    } else {
        p.spineRoll = std::sin(time_ * 0.8f) * 1.0f;
        p.headYaw = std::sin(time_ * 0.35f) * 10.0f;
        p.arm[0].elbow = p.arm[1].elbow = 12.0f + std::sin(time_ * 1.5f) * 2.0f;
    }

    // Right arm: carry, wind up, follow through.
    if (throwTime_ < 0.35f) {
        const float t = throwTime_ / 0.35f;
        p.arm[1] = {Lerp(160.0f, 25.0f, t), 10.0f, 0.0f, Lerp(60.0f, 10.0f, t)};
        p.spinePitch = -12.0f;
        p.torsoYaw = Lerp(-10.0f, 22.0f, t);
    } else if (charge_ > 0.0f) {
        p.arm[1] = {Lerp(90.0f, 165.0f, charge_), 24.0f, 0.0f, Lerp(80.0f, 105.0f, charge_)};
        p.arm[0] = {60.0f, 10.0f, 0.0f, 20.0f};
        p.torsoYaw = -22.0f * charge_;
        p.spinePitch = 6.0f * charge_;
    } else if (holding_) {
        p.arm[1] = {28.0f, 8.0f, 0.0f, 75.0f};
    }
    return p;
}

bool Avatar::TookStep()
{
    const int step = static_cast<int>(phase_ / PI);
    const bool took = step != lastStep_ && grounded_ && !sitting_ && Speed() > 0.5f;
    lastStep_ = step;
    return took;
}

Vector3 Avatar::HandPosition() const
{
    const BodyFrames f = body_.Solve(Root(), pose_);
    return Vector3Transform({0.0f, -0.09f, -0.04f}, f.hand[1]);
}

void Avatar::Draw(Renderer& r) const { body_.Draw(r, Root(), pose_, HeldItem::None, HeldItem::None); }

void Avatar::DrawShadow(Renderer& r) const
{
    r.Draw(Shape::Quad, xf::Compose({feet_.x, feet_.y + 0.02f, feet_.z}, {0.8f, 0.8f, 1.0f}, {-90, 0, 0}), {0, 0, 0, 120},
           Surface{&textures_.Blob(), {1, 1}, 1.0f, 0.0f});
}

// ================================================================== camera
void ThirdPersonCamera::Reset(float yawRad)
{
    yaw_ = yawRad;
    pitch_ = -0.18f;
    dist_ = kFar;
    shoulder_ = 0.0f;
}

void ThirdPersonCamera::Rotate(Vector2 d, float sensitivity, bool invertY)
{
    yaw_ += d.x * 0.0022f * sensitivity;
    pitch_ = Clamp(pitch_ - d.y * 0.0022f * sensitivity * (invertY ? -1.0f : 1.0f), -1.2f, 0.9f);
}

Vector3 ThirdPersonCamera::Forward() const
{
    return {std::cos(pitch_) * std::sin(yaw_), std::sin(pitch_), -std::cos(pitch_) * std::cos(yaw_)};
}

void ThirdPersonCamera::Update(float dt, Vector3 feet, const std::vector<BoundingBox>& solid, float groundY, float ceilingY,
                               bool aiming, float fov, float distance, float pivotHeight)
{
    const float ease = 1.0f - std::exp(-10.0f * dt);
    shoulder_ += ((aiming ? 0.55f : 0.0f) - shoulder_) * ease;
    fov_ += ((aiming ? fov - 14.0f : fov) - fov_) * ease;

    const Vector3 f = Forward();
    const Vector3 right{std::cos(yaw_), 0, std::sin(yaw_)};
    const Vector3 pivot = Vector3Add({feet.x, feet.y + pivotHeight, feet.z}, Vector3Scale(right, shoulder_));

    // How far back can we go before something is in the way?
    float allowed = aiming ? kAim : distance;
    const Ray ray{pivot, Vector3Negate(f)};
    for (const BoundingBox& b : solid) {
        if (CheckCollisionBoxSphere(b, pivot, 0.05f)) continue;
        const RayCollision hit = GetRayCollisionBox(ray, b);
        if (hit.hit && hit.distance > 0.0f) allowed = std::min(allowed, hit.distance - 0.25f);
    }
    if (f.y > 0.01f) allowed = std::min(allowed, (pivot.y - (groundY + 0.25f)) / f.y);
    if (f.y < -0.01f) allowed = std::min(allowed, (ceilingY - 0.2f - pivot.y) / -f.y);
    allowed = std::max(allowed, 0.6f);
    dist_ = allowed < dist_ ? allowed : dist_ + (allowed - dist_) * ease;   // snap in, ease out

    camera_.position = Vector3Subtract(pivot, Vector3Scale(f, dist_));
    if (shake_ > 0.001f) {   // a crash rattles the view
        shakeTime_ += dt;
        camera_.position.x += std::sin(shakeTime_ * 71.0f) * shake_ * 0.22f;
        camera_.position.y += std::sin(shakeTime_ * 93.0f) * shake_ * 0.16f;
        shake_ *= std::exp(-5.0f * dt);
    }
    camera_.target = Vector3Add(camera_.position, f);
    camera_.up = {0, 1, 0};
    camera_.fovy = fov_;
    camera_.projection = CAMERA_PERSPECTIVE;
}

void ThirdPersonCamera::Inside(Vector3 eye, float fov)
{
    camera_.position = eye;
    camera_.target = Vector3Add(eye, Forward());
    camera_.up = {0, 1, 0};
    camera_.fovy = fov_ = fov;
    camera_.projection = CAMERA_PERSPECTIVE;
}

void ThirdPersonCamera::EaseTo(float yawRad, float pitchRad, float amount)
{
    yaw_ += std::remainder(yawRad - yaw_, 2.0f * PI) * amount;
    pitch_ += (pitchRad - pitch_) * amount;
}
