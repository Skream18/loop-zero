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
    if (talkingToPlayer_) {
        // Everything pauses for you: keep the current pose, face you, talk.
        Pose p = target_;
        LookAt(p, playerEye_, 70.0f, 0.4f);
        p.mouthOpen = speaking_ ? Talk(time_) : 0.0f;
        p.browRaise = std::max(p.browRaise, 0.15f);
        target_ = p;
    } else {
        activityTime_ += dt;
        Think(dt);
        if (speaking_) {
            target_.mouthOpen = Talk(time_);
            target_.browRaise = std::max(target_.browRaise, 0.25f);
        }
    }
    // Exponential smoothing: frame-rate independent, never overshoots.
    pose_ = Pose::Lerp(pose_, target_, 1.0f - std::exp(-blendSpeed_ * dt));
}

void NPC::Draw(Renderer& r) const
{
    if (!visible_) return;
    body_.Draw(r, Root(), pose_, leftItem_, rightItem_);
    DrawProps(r);
}

void NPC::DrawTransparent(Renderer& r) const
{
    if (!visible_) return;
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

void NPC::TurnTowards(float yawDeg, float dt, float rate)
{
    const float diff = std::fmod(yawDeg - yawDeg_ + 540.0f, 360.0f) - 180.0f;
    yawDeg_ += diff * std::min(1.0f, dt * rate);
}

// Walks in a straight line with a simple walk cycle. Returns true on arrival.
bool NPC::WalkTowards(Vector3 goal, float speed, float dt, Pose& p)
{
    Vector3 d = Vector3Subtract(goal, position_);
    d.y = 0;
    const float dist = Vector3Length(d);
    if (dist < 0.04f) return true;

    position_ = Vector3Add(position_, Vector3Scale(Vector3Normalize(d), std::min(dist, speed * dt)));
    TurnTowards(std::atan2(-d.x, -d.z) * RAD2DEG, dt, 7.0f);

    walkPhase_ += dt * 7.5f * (speed / 0.95f);
    const float s = std::sin(walkPhase_);
    p.pelvisY = Pose::StandingPelvisY - 0.015f * std::fabs(std::cos(walkPhase_));
    p.pelvisZ = 0.0f;
    p.spinePitch = -3.0f;
    p.leg[0] = {24.0f * s, 2.0f, -std::max(0.0f, 40.0f * std::sin(walkPhase_ + 1.2f)) - 4.0f};
    p.leg[1] = {-24.0f * s, 2.0f, -std::max(0.0f, -40.0f * std::sin(walkPhase_ + 1.2f)) - 4.0f};
    p.arm[0].pitch = -16.0f * s;
    p.arm[1].pitch = 16.0f * s;
    p.arm[0].elbow = p.arm[1].elbow = 18.0f;
    return false;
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
