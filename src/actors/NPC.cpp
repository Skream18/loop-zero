#include "actors/NPC.h"

#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <utility>

NPC::NPC(std::string name, std::string role, const Appearance& look, Vector3 position, float yawDeg,
         const TextureBank& textures, unsigned int seed)
    : position_(position), yawDeg_(yawDeg), home_(position), homeYaw_(yawDeg), body_(look, textures),
      textures_(textures), name_(std::move(name)), role_(std::move(role)), rng_(seed)
{
}

void NPC::SetPossessed(bool possessed)
{
    if (possessed_ && !possessed) returning_ = true;   // walk back to their seat
    possessed_ = possessed;
    lastDriven_ = position_;
    talkingToPlayer_ = false;
}

void NPC::DriveTo(Vector3 feet, float yawDeg)
{
    // Keep the body a little behind the camera, so your view is never blocked
    // by your own shoulders; others still see you walking around.
    const float a = yawDeg * DEG2RAD;
    position_ = {feet.x + std::sin(a) * 0.32f, 0.0f, feet.z + std::cos(a) * 0.32f};
    yawDeg_ = yawDeg;
}

void NPC::Update(float dt)
{
    time_ += dt;
    stepped_ = false;
    startle_ -= dt;
    chatter_ -= dt;
    if (possessed_) {
        // You are walking around in this body.
        Pose p = Pose::Standing();
        const float moved = Vector3Distance(position_, lastDriven_);
        lastDriven_ = position_;
        if (dt > 0.0f && moved > 0.0005f) AnimateWalk(p, dt, Clamp(moved / dt / 2.2f, 0.5f, 2.0f));
        target_ = p;
    } else if (returning_) {
        Pose p = Pose::Standing();
        if (WalkTowards(home_, 1.0f, dt, p)) {
            position_ = home_;
            TurnTowards(homeYaw_, dt, 8.0f);
            if (std::fabs(yawDeg_ - homeYaw_) < 3.0f) {
                yawDeg_ = homeYaw_;
                returning_ = false;
            }
        }
        target_ = p;
    } else if (talkingToPlayer_) {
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
        if (chatter_ > 0.0f) {
            target_.mouthOpen = Talk(time_ * 1.3f + home_.x);
            target_.torsoYaw = std::sin(time_ * 0.7f + home_.x) * 35.0f;
            target_.headYaw = std::sin(time_ * 0.9f) * 30.0f;
            target_.smile = 0.7f;
            target_.arm[1] = {50.0f + std::sin(time_ * 5.0f) * 20.0f, 15.0f, 0.0f, 80.0f};
        }
    }
    if (stare_ && !possessed_) {
        LookAt(target_, playerEye_, 85.0f, 0.6f);
        target_.mouthOpen = 0.0f;
        target_.smile = 0.0f;
        target_.browRaise = -1.0f;
    }
    if (startle_ > 0.0f && !possessed_) {
        // Cartoon flailing.
        target_.arm[0] = {120.0f + std::sin(time_ * 20.0f) * 40.0f, 40.0f, 0.0f, 40.0f};
        target_.arm[1] = {120.0f + std::cos(time_ * 19.0f) * 40.0f, 40.0f, 0.0f, 40.0f};
        target_.headRoll = std::sin(time_ * 15.0f) * 15.0f;
        target_.browRaise = 1.0f;
        target_.mouthOpen = 0.8f;
    }
    // Exponential smoothing: frame-rate independent, never overshoots.
    pose_ = Pose::Lerp(pose_, target_, 1.0f - std::exp(-blendSpeed_ * dt));
}

void NPC::Draw(Renderer& r) const
{
    if (!visible_) return;
    body_.Draw(r, Root(), pose_, leftItem_, rightItem_, possessed_);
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

    AnimateWalk(p, dt, speed / 0.95f);
    return false;
}

void NPC::AnimateWalk(Pose& p, float dt, float speedFactor)
{
    stepped_ = true;
    walkPhase_ += dt * 7.5f * speedFactor;
    const float s = std::sin(walkPhase_);
    p.pelvisY = Pose::StandingPelvisY - 0.015f * std::fabs(std::cos(walkPhase_));
    p.pelvisZ = 0.0f;
    p.spinePitch = -3.0f;
    p.leg[0] = {24.0f * s, 2.0f, -std::max(0.0f, 40.0f * std::sin(walkPhase_ + 1.2f)) - 4.0f};
    p.leg[1] = {-24.0f * s, 2.0f, -std::max(0.0f, -40.0f * std::sin(walkPhase_ + 1.2f)) - 4.0f};
    p.arm[0].pitch = -16.0f * s;
    p.arm[1].pitch = 16.0f * s;
    p.arm[0].elbow = p.arm[1].elbow = 18.0f;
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
