#include "actors/Professor.h"

#include "raymath.h"

#include <cmath>

namespace {

Appearance ProfessorLook()
{
    Appearance a;
    a.skin = {186, 140, 112, 255};
    a.hair = HairStyle::ShortGrey;
    a.hairColor = {176, 174, 168, 255};
    a.moustache = true;
    a.glasses = true;
    a.top = Top::Blazer;
    a.sleeves = Sleeves::Long;
    a.shirt = {164, 134, 96, 255};      // tan blazer
    a.trim = {236, 236, 232, 255};      // white shirt underneath
    a.pants = {72, 58, 48, 255};
    a.shoes = {32, 27, 25, 255};
    a.soles = {20, 20, 20, 255};
    a.height = 1.02f;
    return a;
}

float ShortestAngle(float from, float to)
{
    float d = std::fmod(to - from + 540.0f, 360.0f) - 180.0f;
    return d;
}

} // namespace

Professor::Professor(const TextureBank& textures)
    : NPC("The Professor", "Object-Oriented Programming, 11:00", ProfessorLook(), {3.1f, 0, -4.15f}, 0.0f, textures, 404)
{
    route_ = {
        {{3.1f, 0, -4.15f}, 0.0f, WriteOnBoard, 9.0f},     // at the whiteboard, back to the class
        {{0.9f, 0, -3.35f}, 180.0f, Explain, 8.0f},        // middle of the room, facing everyone
        {{-1.45f, 0, -3.75f}, 160.0f, CheckLaptop, 5.0f},  // beside the lectern
        {{1.6f, 0, -3.5f}, 200.0f, Explain, 6.0f},
    };
    rightItem_ = HeldItem::Marker;
    blendSpeed_ = 7.0f;
    StartActivity(WriteOnBoard, route_[0].seconds);
}

void Professor::CollectColliders(std::vector<BoundingBox>& out) const
{
    out.push_back({{position_.x - 0.3f, 0, position_.z - 0.3f}, {position_.x + 0.3f, 1.8f, position_.z + 0.3f}});
}

void Professor::Walk(float dt, Pose& p)
{
    const Stop& goal = route_[stop_];
    Vector3 d = Vector3Subtract(goal.position, position_);
    d.y = 0;
    const float dist = Vector3Length(d);
    if (dist < 0.05f) {
        walking_ = false;
        return;
    }
    const float speed = 0.95f;
    const Vector3 step = Vector3Scale(Vector3Normalize(d), std::min(dist, speed * dt));
    position_ = Vector3Add(position_, step);
    const float wantYaw = std::atan2(-d.x, -d.z) * RAD2DEG;
    yawDeg_ += ShortestAngle(yawDeg_, wantYaw) * std::min(1.0f, dt * 6.0f);

    // Walk cycle: legs swing in opposite phase, arms swing against the legs.
    walkPhase_ += dt * 7.5f;
    const float s = std::sin(walkPhase_);
    p.leg[0].hip = 24.0f * s;
    p.leg[1].hip = -24.0f * s;
    p.leg[0].knee = -std::max(0.0f, 40.0f * std::sin(walkPhase_ + 1.2f)) - 4.0f;
    p.leg[1].knee = -std::max(0.0f, -40.0f * std::sin(walkPhase_ + 1.2f)) - 4.0f;
    p.arm[0].pitch = -16.0f * s;
    p.arm[1].pitch = 16.0f * s;
    p.arm[0].elbow = p.arm[1].elbow = 18.0f;
    p.pelvisY = Pose::StandingPelvisY - 0.015f * std::fabs(std::cos(walkPhase_));
    p.spinePitch = -3.0f;
}

void Professor::Think(float dt)
{
    const float t = time_;
    Pose p = Pose::Standing();

    if (walking_) {
        Walk(dt, p);
        if (!walking_) StartActivity(route_[stop_].activity, route_[stop_].seconds);
        target_ = p;
        return;
    }

    const Stop& here = route_[stop_];
    yawDeg_ += ShortestAngle(yawDeg_, here.faceYawDeg) * std::min(1.0f, dt * 3.0f);

    switch (activity_) {
    case WriteOnBoard:
        // Right arm up at the board, the marker making small loops.
        p.arm[1] = {112.0f + std::sin(t * 5.0f) * 7.0f, 14.0f + std::cos(t * 5.0f) * 6.0f, 0.0f, 28.0f};
        p.arm[0] = {8.0f, 8.0f, 0.0f, 20.0f};
        p.headPitch = 10.0f;
        p.headYaw = std::sin(t * 0.6f) * 6.0f;
        // Every few seconds he glances back over his shoulder at the class.
        if (std::fmod(t, 4.5f) > 3.6f) {
            p.headYaw = -60.0f;
            p.torsoYaw = -20.0f;
            p.mouthOpen = Talk(t);
        }
        break;
    case Explain:
        p.arm[0] = {35.0f + std::sin(t * 2.2f) * 14.0f, 18.0f, 10.0f, 70.0f + std::sin(t * 1.7f) * 15.0f};
        p.arm[1] = {42.0f + std::sin(t * 2.6f + 1.0f) * 18.0f, 16.0f, -10.0f, 78.0f + std::sin(t * 2.0f) * 12.0f};
        p.headYaw = std::sin(t * 0.5f) * 30.0f;
        p.headPitch = -4.0f;
        p.mouthOpen = Talk(t);
        p.browRaise = 0.2f + std::sin(t * 0.9f) * 0.3f;
        break;
    case CheckLaptop:
        p.spinePitch = -14.0f;
        p.headPitch = -30.0f;
        p.headYaw = 20.0f;
        p.arm[0] = {45.0f, 10.0f, 0.0f, 50.0f};
        p.arm[1] = {20.0f, 10.0f, 0.0f, 40.0f};
        break;
    }

    if (PlayerNear(2.0f)) {
        LookAt(p, playerEye_, 60.0f, 0.3f);
        p.browRaise = -0.2f;   // "Shouldn't you be in your seat?"
    }

    if (ActivityFinished()) {
        stop_ = (stop_ + 1) % route_.size();
        walking_ = true;
    }
    target_ = p;
}
