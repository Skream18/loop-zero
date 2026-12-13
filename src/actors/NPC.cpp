#include "actors/NPC.h"

#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <utility>

NPC::NPC(std::string name, std::string role, const Appearance& look, Vector3 position, float yawDeg,
         const TextureBank& textures, unsigned int seed)
    : position_(position), yawDeg_(yawDeg), body_(look, textures), textures_(textures),
      name_(std::move(name)), role_(std::move(role)), rng_(seed)
{
}

void NPC::Update(float dt)
{
    time_ += dt;
    activityTime_ += dt;
    Think(dt);
    if (speaking_) {
        target_.mouthOpen = Talk(time_);
        target_.browRaise = std::max(target_.browRaise, 0.25f);
    }
    // Exponential smoothing: frame-rate independent, never overshoots.
    pose_ = Pose::Lerp(pose_, target_, 1.0f - std::exp(-blendSpeed_ * dt));
}

void NPC::Draw(Renderer& r) const
{
    body_.Draw(r, Root(), pose_, leftItem_, rightItem_);
    DrawProps(r);
}

void NPC::DrawTransparent(Renderer& r) const
{
    r.Draw(Shape::Quad, xf::Compose({position_.x, 0.005f, position_.z}, {0.75f, 0.75f, 1.0f}, {-90, 0, 0}),
           {0, 0, 0, 120}, Surface{&textures_.Blob(), {1, 1}, 1.0f, 0.0f});
}

Vector3 NPC::HeadPosition() const
{
    const BodyFrames f = body_.Solve(Root(), pose_);
    return Vector3Transform({0, 0.12f, 0}, f.head);
}

bool NPC::PlayerNear(float distance) const
{
    return Vector3Distance(playerEye_, HeadPosition()) < distance;
}

// Turn head (and part of the torso) towards a point in the world.
void NPC::LookAt(Pose& p, Vector3 worldPoint, float headLimitDeg, float torsoShare) const
{
    const Vector3 head = HeadPosition();
    Vector3 d = Vector3Subtract(worldPoint, head);
    d = Vector3Transform(d, MatrixRotateY(-yawDeg_ * DEG2RAD));      // into the NPC's own space
    const float yaw = std::atan2(-d.x, -d.z) * RAD2DEG;              // + = to the left
    const float pitch = std::atan2(d.y, std::sqrt(d.x * d.x + d.z * d.z)) * RAD2DEG;

    const float torso = Clamp(yaw * torsoShare, -50.0f, 50.0f);
    p.torsoYaw = torso;
    p.headYaw = Clamp(yaw - torso, -headLimitDeg, headLimitDeg);
    p.headPitch = Clamp(pitch - p.spinePitch * 0.5f, -40.0f, 35.0f);
}

float NPC::Random(float lo, float hi)
{
    return std::uniform_real_distribution<float>(lo, hi)(rng_);
}

float NPC::Talk(float t)
{
    const float v = 0.5f + 0.5f * std::sin(t * 13.0f) * std::sin(t * 3.7f + 1.0f);
    return Clamp(v * 1.2f - 0.1f, 0.0f, 1.0f);
}

void NPC::StartActivity(int activity, float lengthSeconds)
{
    activity_ = activity;
    activityTime_ = 0.0f;
    activityLength_ = lengthSeconds;
}
