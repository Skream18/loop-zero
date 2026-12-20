#include "sports/Sport.h"

#include "core/Transform.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace {
const char* kNames[] = {"Hamza", "Bilal", "Usman", "Saad", "Zain", "Talha", "Danish", "Omar", "Faizan", "Rehan", "Arslan", "Kashif",
                        "Shahid", "Imad", "Waleed", "Azhar", "Yasir", "Junaid", "Haris", "Fakhar", "Naseem", "Sarfaraz"};

Appearance KitLook(unsigned seed, Color kit, Color pants)
{
    std::mt19937 rng(seed * 7919u + 3u);
    const Color skins[5] = {{198, 152, 122, 255}, {186, 140, 110, 255}, {172, 124, 96, 255}, {206, 162, 132, 255}, {158, 112, 86, 255}};
    Appearance a;
    a.skin = skins[rng() % 5];
    a.hair = rng() % 3 ? HairStyle::Curly : HairStyle::CurlyFull;
    a.hairColor = rng() % 2 ? Color{26, 21, 19, 255} : Color{44, 32, 26, 255};
    a.height = 0.97f + 0.01f * static_cast<float>(rng() % 8);
    a.beard = rng() % 3 == 0;
    a.stubble = rng() % 3 == 0;
    a.top = Top::Polo;
    a.sleeves = Sleeves::Short;
    a.shirt = a.trim = kit;
    a.pants = pants;
    a.shoes = {236, 236, 232, 255};
    return a;
}
} // namespace

// ================================================================== athlete
Athlete::Athlete(std::string name, const Appearance& look, const TextureBank& t) : name_(std::move(name)), body_(look, t), textures_(t) {}

void Athlete::Place(Vector3 p, float yawDeg)
{
    pos = p;
    ground_ = p.y;
    yaw_ = yawDeg;
    vel = {0, 0, 0};
    upSpeed_ = 0.0f;
    animLength_ = 0.0f;
}

Vector3 Athlete::Forward() const { return {-std::sin(yaw_ * DEG2RAD), 0, -std::cos(yaw_ * DEG2RAD)}; }

void Athlete::Run(Vector3 want, float dt, float grip)
{
    Vector3 change{want.x - vel.x, 0, want.z - vel.z};
    const float need = Vector3Length(change), most = grip * dt;
    if (need > most) change = Vector3Scale(change, most / need);
    vel.x += change.x;
    vel.z += change.z;
    if (Vector3Length({vel.x, 0, vel.z}) > 0.6f && !Busy()) FaceYaw(std::atan2(-vel.x, -vel.z) * RAD2DEG, dt, 10.0f);
}

bool Athlete::GoTo(Vector3 target, float speed, float dt)
{
    const Vector3 d{target.x - pos.x, 0, target.z - pos.z};
    const float dist = Vector3Length(d);
    if (dist < 0.12f) {
        Stop(dt);
        return true;
    }
    // Slow down in time to stop on the spot.
    Run(Vector3Scale(d, std::min(speed, std::sqrt(2.0f * 9.0f * dist)) / dist), dt, 18.0f);
    return dist < 0.3f;
}

void Athlete::FaceYaw(float want, float dt, float rate) { yaw_ += std::remainder(want - yaw_, 360.0f) * std::min(1.0f, dt * rate); }

void Athlete::Face(Vector3 p, float dt, float rate)
{
    const float dx = p.x - pos.x, dz = p.z - pos.z;
    if (dx * dx + dz * dz > 0.01f) FaceYaw(std::atan2(-dx, -dz) * RAD2DEG, dt, rate);
}

void Athlete::Jump(float speed)
{
    if (!InAir()) upSpeed_ = speed;
}

void Athlete::Play(Anim a, float seconds)
{
    anim_ = a;
    animTime_ = 0.0f;
    animLength_ = seconds;
}

void Athlete::Update(float dt)
{
    time_ += dt;
    animTime_ += dt;
    pos.x += vel.x * dt;
    pos.z += vel.z * dt;
    upSpeed_ -= 9.8f * dt;
    pos.y += upSpeed_ * dt;
    if (pos.y <= ground_) {
        pos.y = ground_;
        upSpeed_ = 0.0f;
    }
    const float speed = std::hypot(vel.x, vel.z);
    if (speed > 0.2f && !InAir()) phase_ += dt * (3.6f + speed * 1.4f);
    pose_ = Pose::Lerp(pose_, BuildPose(), 1.0f - std::exp(-18.0f * dt));
}

Pose Athlete::BuildPose() const
{
    Pose p = Pose::Standing();
    const float speed = std::hypot(vel.x, vel.z), s = std::sin(phase_), lift = std::sin(phase_ + 1.2f);
    if (speed > 0.25f) {
        const float run = Clamp((speed - 2.0f) / 3.5f, 0.0f, 1.0f), leg = Lerp(24.0f, 46.0f, run), knee = Lerp(40.0f, 85.0f, run);
        p.leg[0] = {leg * s, 2.0f, -std::max(0.0f, knee * lift) - 5.0f};
        p.leg[1] = {-leg * s, 2.0f, -std::max(0.0f, -knee * lift) - 5.0f};
        p.arm[0] = {-leg * s, 6.0f, 0.0f, Lerp(20.0f, 80.0f, run)};
        p.arm[1] = {leg * s, 6.0f, 0.0f, Lerp(20.0f, 80.0f, run)};
        p.spinePitch = Lerp(-3.0f, -13.0f, run);
    } else {
        p.spineRoll = std::sin(time_ * 0.9f + pos.x) * 1.5f;
        p.leg[0] = {10.0f, 6.0f, -16.0f};
        p.leg[1] = {10.0f, 6.0f, -16.0f};
        p.pelvisY -= 0.03f;
        p.spinePitch = -8.0f;
        p.arm[0] = p.arm[1] = {20.0f, 14.0f, 0.0f, 40.0f};
    }
    if (bat_ && !Busy()) {   // both hands on the bat, resting or running with it
        p.arm[0] = {30.0f, -6.0f, 12.0f, 30.0f};
        p.arm[1] = {30.0f, -6.0f, -12.0f, 30.0f};
        if (speed < 0.3f) p.spinePitch = -20.0f;
    }
    if (!Busy()) return p;

    const float t = Clamp(animTime_ / animLength_, 0.0f, 1.0f);
    switch (anim_) {
    case Anim::Kick: {
        const float k = t < 0.35f ? Lerp(0.0f, -45.0f, t / 0.35f) : Lerp(-45.0f, 75.0f, std::min(1.0f, (t - 0.35f) / 0.3f));
        p.leg[1] = {k, 3.0f, t < 0.4f ? -70.0f : -8.0f};
        p.leg[0] = {8.0f, 3.0f, -14.0f};
        p.arm[0] = {50.0f, 40.0f, 0.0f, 20.0f};
        p.arm[1] = {-30.0f, 35.0f, 0.0f, 20.0f};
        p.spinePitch = 6.0f;
        break;
    }
    case Anim::Slide:
        p.pelvisY = 0.35f;
        p.spinePitch = 38.0f;
        p.leg[0] = {80.0f, 4.0f, -6.0f};
        p.leg[1] = {55.0f, 10.0f, -80.0f};
        p.arm[0] = p.arm[1] = {-30.0f, 40.0f, 0.0f, 10.0f};
        break;
    case Anim::DiveLeft:
    case Anim::DiveRight:
        p.arm[0] = p.arm[1] = {172.0f, 8.0f, 0.0f, 6.0f};
        p.leg[0] = {14.0f, 6.0f, -20.0f};
        p.leg[1] = {-6.0f, 8.0f, -30.0f};
        p.spinePitch = 0.0f;
        break;
    case Anim::Swing: {   // bat: back, through the ball, round
        const float k = t < 0.25f ? Lerp(0.0f, 1.0f, t / 0.25f) : Lerp(1.0f, -1.4f, std::min(1.0f, (t - 0.25f) / 0.35f));
        p.torsoYaw = -45.0f * k;
        p.arm[0] = {70.0f - 20.0f * k, -10.0f + 14.0f * k, 20.0f, 34.0f};
        p.arm[1] = {70.0f + 50.0f * k, 10.0f * k, -10.0f, 40.0f + 30.0f * std::max(0.0f, k)};
        p.leg[0] = {26.0f, 6.0f, -20.0f};
        p.leg[1] = {-14.0f, 6.0f, -14.0f};
        break;
    }
    case Anim::Block:
        p.arm[0] = {52.0f, -8.0f, 12.0f, 22.0f};
        p.arm[1] = {46.0f, -8.0f, -12.0f, 22.0f};
        p.leg[0] = {34.0f, 4.0f, -36.0f};
        p.spinePitch = -24.0f;
        break;
    case Anim::Bowl: {   // the arm comes right over the top
        const float a = Lerp(-60.0f, 330.0f, std::min(1.0f, t * 1.4f));
        p.arm[1] = {a, 8.0f, 0.0f, 2.0f};
        p.arm[0] = {Lerp(150.0f, 0.0f, t), 12.0f, 0.0f, 20.0f};
        p.leg[0] = {Lerp(60.0f, 10.0f, t), 4.0f, -20.0f};
        p.leg[1] = {Lerp(-20.0f, 40.0f, t), 4.0f, -40.0f};
        p.spinePitch = Lerp(10.0f, -32.0f, t);
        break;
    }
    case Anim::Throw:
        p.arm[1] = {Lerp(175.0f, 20.0f, t), 12.0f, 0.0f, Lerp(90.0f, 6.0f, t)};
        p.torsoYaw = Lerp(-26.0f, 22.0f, t);
        p.leg[0] = {28.0f, 4.0f, -14.0f};
        break;
    case Anim::Bump:   // forearms together, knees bent
        p.arm[0] = {Lerp(36.0f, 74.0f, t), -14.0f, 0.0f, 2.0f};
        p.arm[1] = {Lerp(36.0f, 74.0f, t), -14.0f, 0.0f, 2.0f};
        p.leg[0] = p.leg[1] = {46.0f, 12.0f, -76.0f};
        p.pelvisY = 0.72f;
        p.spinePitch = -16.0f;
        break;
    case Anim::Set:
        p.arm[0] = p.arm[1] = {Lerp(140.0f, 172.0f, t), 8.0f, 0.0f, Lerp(80.0f, 8.0f, t)};
        p.headPitch = 25.0f;
        break;
    case Anim::Spike:
    case Anim::Serve:
        p.arm[1] = {t < 0.4f ? Lerp(120.0f, 190.0f, t / 0.4f) : Lerp(190.0f, 30.0f, (t - 0.4f) / 0.6f), 12.0f, 0.0f, t < 0.4f ? 85.0f : 6.0f};
        p.arm[0] = {Lerp(160.0f, 20.0f, t), 14.0f, 0.0f, 16.0f};
        p.torsoYaw = Lerp(-24.0f, 24.0f, t);
        p.leg[0] = p.leg[1] = {-10.0f, 5.0f, -50.0f * (1.0f - t)};
        p.spinePitch = Lerp(16.0f, -18.0f, t);
        break;
    case Anim::Cheer:
        p.arm[0] = {165.0f + std::sin(time_ * 12.0f) * 12.0f, 22.0f, 0.0f, 14.0f};
        p.arm[1] = {165.0f - std::sin(time_ * 12.0f) * 12.0f, 22.0f, 0.0f, 14.0f};
        p.smile = 1.0f;
        p.mouthOpen = 0.6f;
        break;
    case Anim::Sad:
        p.arm[0] = p.arm[1] = {150.0f, 34.0f, 0.0f, 130.0f};   // hands on the head
        p.headPitch = -24.0f;
        p.spinePitch = -10.0f;
        break;
    case Anim::Crouch:
        p.pelvisY = 0.5f;
        p.leg[0] = p.leg[1] = {95.0f, 18.0f, -128.0f};
        p.arm[0] = p.arm[1] = {62.0f, -4.0f, 0.0f, 30.0f};
        p.spinePitch = -20.0f;
        break;
    case Anim::Catch:
        p.arm[0] = p.arm[1] = {Lerp(90.0f, 130.0f, t), -8.0f, 0.0f, 40.0f};
        p.headPitch = 12.0f;
        break;
    default: break;
    }
    return p;
}

Matrix Athlete::Root() const
{
    if (Busy() && (anim_ == Anim::DiveLeft || anim_ == Anim::DiveRight)) {   // the whole body tips over
        const float t = Clamp(animTime_ / 0.35f, 0.0f, 1.0f), side = anim_ == Anim::DiveLeft ? 1.0f : -1.0f;
        const Matrix tip = MatrixMultiply(MatrixMultiply(MatrixTranslate(0, -0.95f, 0), MatrixRotateZ(side * 82.0f * t * DEG2RAD)), MatrixTranslate(0, 0.95f - 0.45f * t, 0));
        return MatrixMultiply(tip, xf::Pose(pos, yaw_));
    }
    return xf::Pose(pos, yaw_);
}

Vector3 Athlete::HandPosition() const { return Vector3Transform({0, -0.09f, -0.04f}, body_.Solve(Root(), pose_).hand[1]); }

void Athlete::Draw(Renderer& r) const
{
    const BodyFrames f = body_.Draw(r, Root(), pose_, HeldItem::None, HeldItem::None);
    if (!bat_) return;
    // Handle and blade in one line, tilted forward from the hand that holds it.
    const Matrix grip = MatrixMultiply(MatrixMultiply(MatrixRotateX(28 * DEG2RAD), MatrixTranslate(0, -0.08f, -0.02f)), f.hand[1]);
    auto part = [&](Vector3 c, Vector3 size, Color col) { r.Draw(Shape::Cube, MatrixMultiply(xf::Compose(c, size), grip), col); };
    part({0, -0.06f, 0}, {0.035f, 0.32f, 0.035f}, {40, 60, 130, 255});
    part({0, -0.48f, 0}, {0.11f, 0.54f, 0.045f}, {224, 196, 140, 255});
    part({0, -0.48f, 0.025f}, {0.04f, 0.5f, 0.02f}, {206, 176, 120, 255});
}

void Athlete::DrawShadow(Renderer& r) const
{
    r.Draw(Shape::Quad, xf::Compose({pos.x, ground_ + 0.03f, pos.z}, {0.8f, 0.8f, 1}, {-90, 0, 0}), {0, 0, 0, 120},
           Surface{&textures_.Blob(), {1, 1}, 1.0f, 0.0f, 1.0f, false});
}

// ===================================================================== ball
bool SportBall::Step(float dt)
{
    const bool air = pos.y > ground + radius + 0.02f || vel.y > 0.05f;
    if (air) {
        vel.y -= 9.81f * dt;
        vel = Vector3Add(vel, Vector3Scale(curve, dt));
        vel = Vector3Scale(vel, 1.0f / (1.0f + drag * dt));
    }
    pos = Vector3Add(pos, Vector3Scale(vel, dt));
    const float flat = std::hypot(vel.x, vel.z);
    turn += flat * dt / radius * RAD2DEG;
    if (pos.y > ground + radius) return false;
    pos.y = ground + radius;
    if (vel.y < -1.0f) {
        vel.y = -vel.y * bounce;
        vel.x *= 0.82f;
        vel.z *= 0.82f;
        curve = {0, 0, 0};
        return true;
    }
    vel.y = 0.0f;
    const float keep = flat > 0.0f ? std::max(0.0f, flat - roll * dt) / flat : 0.0f;
    vel.x *= keep;
    vel.z *= keep;
    return false;
}

Vector3 SportBall::Arc(Vector3 from, Vector3 to, float top)
{
    const float g = 9.81f;
    top = std::max({top, from.y + 0.05f, to.y + 0.05f});
    const float up = std::sqrt(2 * g * (top - from.y)), t = up / g + std::sqrt(2 * (top - to.y) / g);
    return {(to.x - from.x) / t, up, (to.z - from.z) / t};
}

Vector3 SportBall::Landing(float height, float* seconds) const
{
    const float g = 9.81f, d = vel.y * vel.y + 2 * g * (pos.y - height);
    const float t = d <= 0 ? 0.0f : std::max(0.0f, (vel.y + std::sqrt(d)) / g);
    if (seconds) *seconds = t;
    return {pos.x + vel.x * t + 0.5f * curve.x * t * t, height, pos.z + vel.z * t + 0.5f * curve.z * t * t};
}

// ==================================================================== sport
Athlete& Sport::Add(Color kit, Color pants, const Recruit* pal, bool you)
{
    const int n = nextName_++;
    Appearance look = KitLook(static_cast<unsigned>(n) + static_cast<unsigned>(rng_() % 1000) * 31u, kit, pants);
    std::string name = kNames[n % 22];
    if (you) {
        look.skin = {190, 146, 116, 255};
        look.hair = HairStyle::Curly;
        look.hairColor = {34, 26, 22, 255};
        look.beard = look.stubble = false;
        name = "You";
    } else if (pal) {   // your friend keeps their face and gets the team's kit
        look = pal->look;
        look.top = Top::Polo;
        look.shirt = look.trim = kit;
        look.pants = pants;
        look.belt = false;
        name = pal->name;
    }
    players_.push_back(std::make_unique<Athlete>(name, look, textures_));
    return *players_.back();
}

void Sport::Common(float dt)
{
    time_ += dt;
    messageTime_ -= dt;
    if (messageTime_ <= 0.0f) message_.clear();
    for (auto& a : players_) a->Update(dt);
}

Vector3 Sport::Steer(const SportInput& in)
{
    const Vector3 f{std::sin(in.camYaw), 0, -std::cos(in.camYaw)}, r{std::cos(in.camYaw), 0, std::sin(in.camYaw)};
    const Vector3 v = Vector3Add(Vector3Scale(f, in.move.y), Vector3Scale(r, in.move.x));
    const float len = Vector3Length(v);
    return len > 1.0f ? Vector3Scale(v, 1.0f / len) : v;
}

void Sport::Draw(Renderer& r) const
{
    for (const auto& a : players_) a->Draw(r);
    DrawBall(r);
}

void Sport::DrawTransparent(Renderer& r) const
{
    for (const auto& a : players_) a->DrawShadow(r);
    r.Draw(Shape::Quad, xf::Compose({ball_.pos.x, ball_.ground + 0.035f, ball_.pos.z}, {ball_.radius * 4, ball_.radius * 4, 1}, {-90, 0, 0}), {0, 0, 0, 150},
           Surface{&textures_.Blob(), {1, 1}, 1.0f, 0.0f, 1.0f, false});
}

void Sport::DrawBall(Renderer& r) const
{
    const float k = ball_.radius;
    const Matrix spin = MatrixMultiply(MatrixMultiply(MatrixRotateX(ball_.turn * DEG2RAD), MatrixRotateY(std::atan2(ball_.vel.x, ball_.vel.z))),
                                       MatrixTranslate(ball_.pos.x, ball_.pos.y, ball_.pos.z));
    r.Draw(Shape::Sphere, MatrixMultiply(MatrixScale(k, k, k), spin), {244, 244, 240, 255});
    for (int i = 0; i < 6; ++i) {   // dark patches show the spin
        const float a = i * 60.0f * DEG2RAD, y = i % 2 ? 0.5f : -0.5f;
        r.Draw(Shape::Sphere, MatrixMultiply(xf::Compose({std::cos(a) * k * 0.76f, y * k, std::sin(a) * k * 0.76f}, {k * 0.33f, k * 0.33f, k * 0.33f}), spin), {34, 36, 44, 255});
    }
}

void Sport::Ring(Renderer& r, Vector3 at, float radius, Color c)
{
    for (int i = 0; i < 20; ++i) {
        const float a = i * 18.0f;
        r.Draw(Shape::Cube, xf::Compose({at.x + std::cos(a * DEG2RAD) * radius, at.y + 0.05f, at.z + std::sin(a * DEG2RAD) * radius},
                                        {0.06f, 0.02f, radius * 0.28f}, {0, -a, 0}), c, Surface{nullptr, {1, 1}, 1.0f, 1.2f, 1.0f, false});
    }
}

void Sport::Arrow(Renderer& r, Vector3 p, Color c)
{
    for (int i = 0; i < 3; ++i) r.Draw(Shape::Cube, xf::Compose({p.x, p.y + i * 0.07f, p.z}, {0.06f + i * 0.08f, 0.06f, 0.06f + i * 0.08f}), c, Surface{nullptr, {1, 1}, 1.0f, 1.2f, 1.0f, false});
}
