#include "sports/Volleyball.h"

#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kPassAt = 1.05f;     // height for a forearm pass
constexpr float kSetAt = 2.05f;      // height for a set
constexpr float kSpikeAt = 2.85f;    // height for a spike
constexpr int kPracticeBalls = 12;
float Flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
} // namespace

Volleyball::Volleyball(const TextureBank& t, unsigned seed, bool practice, const std::vector<Recruit>& friends) : Sport(t, seed), practice_(practice)
{
    const Color blue{40, 96, 190, 255}, red{200, 50, 56, 255}, dark{30, 32, 44, 255}, white{240, 240, 236, 255};
    for (int i = 0; i < 6; ++i)
        Add(i < 3 ? blue : red, i < 3 ? white : dark, i > 0 && i < 3 && i - 1 < static_cast<int>(friends.size()) ? &friends[static_cast<size_t>(i - 1)] : nullptr, i == 0);
    ball_.radius = 0.105f;
    ball_.bounce = 0.55f;
    ball_.drag = 0.0f;
    for (int i = 0; i < 6; ++i) players_[static_cast<size_t>(i)]->Place(Home(i), TeamOf(i) == 0 ? -90.0f : 90.0f);
    StartServe(practice_ ? 1 : 0);
    Shout(practice_ ? "Practice: pass, set and spike!" : "First to 11!", 2.0f);
}

// Three places on each side: two near the net, one at the back. They rotate.
Vector3 Volleyball::Home(int i) const
{
    const int team = TeamOf(i), place = (i % 3 + turn_[team]) % 3;
    const Vector2 spots[3] = {{6.3f, 0.0f}, {2.9f, -2.3f}, {2.9f, 2.3f}};
    return {Centre.x + Side(team) * spots[place].x, 0, Centre.z + Side(team) * -spots[place].y};
}

void Volleyball::StartServe(int team)
{
    phase_ = Phase::Serve;
    phaseTime_ = 0.0f;
    serving_ = team;
    side_ = team;
    touches_ = 0;
    last_ = assigned_ = -1;
    charging_ = false;
    power_ = 0.0f;
    rally_ = 0;
    serveAim_ = 0.0f;
    ball_.vel = {0, 0, 0};
}

void Volleyball::Touch(int i, Vector3 v, Sfx sound)
{
    const int team = TeamOf(i);
    touches_ = team == side_ ? touches_ + 1 : 1;
    side_ = team;
    last_ = i;
    ball_.vel = v;
    ++rally_;
    longest_ = std::max(longest_, rally_);
    Sound(sound, ball_.pos, 0.8f, 1.1f);
    Assign();
}

void Volleyball::Spike(int i, Vector3 target, float quality)
{
    // Straight and fast, but it has to clear the net.
    const Vector3 from = ball_.pos;
    float speed = 11.0f + 5.0f * quality;
    Vector3 v{};
    for (int tries = 0; tries < 12; ++tries) {
        const float d = std::hypot(target.x - from.x, target.z - from.z), t = d / speed;
        v = {(target.x - from.x) / t, (target.y - from.y + 0.5f * 9.81f * t * t) / t, (target.z - from.z) / t};
        const float toNet = (Centre.x - from.x) / v.x, y = from.y + v.y * toNet - 0.5f * 9.81f * toNet * toNet;
        if (toNet < 0 || y > NetHigh + 0.16f) break;
        speed *= 0.9f;   // softer, so it drops over
    }
    if (quality < 0.35f) v.y -= 1.2f;   // mistimed: into the net
    players_[static_cast<size_t>(i)]->Play(Athlete::Anim::Spike, 0.45f);
    ++spikes_;
    Touch(i, v, Sfx::Thud);
}

// The right hit for the moment: pass to the setter, set for the attacker, then over the net.
void Volleyball::PlayBall(int i, bool human, float quality)
{
    Athlete& a = *players_[static_cast<size_t>(i)];
    const int team = TeamOf(i);
    const float s = Side(team);
    const int count = side_ == team ? touches_ : 0;
    const float off = (1.0f - quality) * 2.4f;
    const Vector3 miss{Gauss(0.25f) + Gauss(off), 0, Gauss(0.25f) + Gauss(off)};
    if (count < 2 && !practice_) {
        Vector3 to{Centre.x + s * 1.5f, kSetAt, Centre.z};                    // to the setter's place
        if (count == 1) to = {Centre.x + s * 1.35f, kSpikeAt, Centre.z + (Rand(0, 1) < 0.5f ? -2.4f : 2.4f)};
        to = Vector3Add(to, Vector3Scale(miss, 0.45f));
        a.Play(ball_.pos.y > 1.6f ? Athlete::Anim::Set : Athlete::Anim::Bump, 0.35f);
        Touch(i, SportBall::Arc(ball_.pos, to, count == 0 ? 4.3f : 4.7f), Sfx::BallBounce);
        return;
    }
    // Last touch from below: a high ball to the other side.
    a.Play(ball_.pos.y > 1.6f ? Athlete::Anim::Set : Athlete::Anim::Bump, 0.35f);
    const Vector3 to{Centre.x - s * Rand(4.0f, 7.5f) + miss.x, 0, Centre.z + Rand(-3, 3) + miss.z};
    Touch(i, SportBall::Arc(ball_.pos, to, 4.6f), Sfx::BallBounce);
    (void)human;
}

// Who should take the ball that is coming down?
void Volleyball::Assign()
{
    assigned_ = -1;
    landing_ = ball_.Landing(kPassAt);
    const int team = landing_.x < Centre.x ? 0 : 1;
    const int count = side_ == team ? touches_ : 0;
    if (count >= 3) return;
    float best = 1e9f;
    for (int i = team * 3; i < team * 3 + 3; ++i) {
        if (i == last_) continue;
        float d = Flat(players_[static_cast<size_t>(i)]->pos, landing_);
        if (i == 0) d -= 1.2f;   // close ones are yours
        if (d < best) { best = d; assigned_ = i; }
    }
    if (practice_) assigned_ = team == 0 ? 0 : -1;
}

void Volleyball::Computer(int i, float dt)
{
    Athlete& a = *players_[static_cast<size_t>(i)];
    const int team = TeamOf(i);
    const float s = Side(team);
    if (phase_ == Phase::Rally && i == assigned_) {
        const int count = side_ == team ? touches_ : 0;
        float when = 0.0f;
        const float height = count == 2 ? kSpikeAt : count == 1 ? kSetAt : kPassAt;
        Vector3 at = ball_.Landing(height, &when);
        if (count == 2 && when > 0.05f) at.x += s * 0.35f;   // come from behind the ball
        const float d = Flat(a.pos, at);
        a.GoTo({at.x, 0, at.z}, 5.2f, dt);
        a.Face(ball_.pos, dt);
        if (count == 2 && ball_.vel.y < 0 && d < 1.0f && when < 0.38f && when > 0.0f) a.Jump(4.0f);
        const bool near = Flat(a.pos, ball_.pos) < 0.95f;
        if (!near || ball_.vel.y > 0.5f) return;
        if (count == 2 && a.InAir() && ball_.pos.y < kSpikeAt + 0.2f && ball_.pos.y > 2.35f) {
            Spike(i, {Centre.x - s * Rand(4.5f, 8.4f), 0, Centre.z + Rand(-3.9f, 3.9f)}, Rand(0, 1) < 0.1f ? 0.2f : Rand(0.5f, 1.0f));
        } else if (ball_.pos.y < (count == 1 ? kSetAt : kPassAt) + 0.1f) {
            const float hard = Vector3Length(ball_.vel);   // hard balls are harder to control
            const float q = Clamp(1.12f - hard * 0.035f + Gauss(0.12f), 0.0f, 1.0f);
            if (q < 0.42f && Rand(0, 1) < 0.5f) {   // shanked
                a.Play(Athlete::Anim::Bump, 0.35f);
                Touch(i, {Rand(-5, 5), Rand(2, 4), Rand(-6, 6)}, Sfx::BallBounce);
            } else {
                PlayBall(i, false, q);
            }
        }
        return;
    }
    Vector3 home = Home(i);
    if (phase_ == Phase::Rally && side_ != team && i % 3 != 0) home.x = Centre.x + s * 2.4f;   // ready at the net
    a.GoTo(home, 4.2f, dt);
    if (Flat(a.pos, home) < 0.4f) a.Face(ball_.pos, dt);
}

void Volleyball::You(float dt, const SportInput& in)
{
    Athlete& a = *players_[0];
    if (!a.InAir()) a.Run(Vector3Scale(Steer(in), in.sprint ? 6.4f : 4.8f), dt, 24.0f);
    if (Vector3Length({a.vel.x, 0, a.vel.z}) < 0.6f) a.Face(ball_.pos, dt);
    if (in.jump) a.Jump(4.1f);
    swing_ -= dt;
    if (in.fire && !charging_) swing_ = 0.28f;    // a fresh click counts for a moment, so early is fine
    charging_ = in.fire;
    if (in.action) swing_ = 0.28f;
    if (phase_ != Phase::Rally || swing_ <= 0.0f || last_ == 0) return;
    const bool mine = ball_.pos.x < Centre.x + 0.3f;
    const int count = side_ == 0 ? touches_ : 0;
    if (!mine || count >= 3) return;
    const float flat = Flat(a.pos, ball_.pos), high = ball_.pos.y - a.pos.y;
    if (a.InAir() && ball_.pos.y > 2.2f && flat < 1.35f && high < 3.0f) {   // SPIKE, towards where you push
        const float quality = Clamp(1.15f - flat * 0.45f - std::fabs(ball_.pos.y - kSpikeAt) * 0.5f, 0.0f, 1.0f);
        const Vector3 target{Centre.x + (in.move.y < 0 ? 3.2f : 7.4f) + Gauss(0.3f), 0, Centre.z + Clamp(Steer(in).z * 3.6f + Gauss(0.35f), -4.2f, 4.2f)};
        swing_ = 0;
        ++hits_;
        Spike(0, target, quality);
        Shout(quality > 0.75f ? "SMASH!" : "Spike!", 0.9f);
    } else if (flat < 1.45f && ball_.pos.y < 2.5f && ball_.pos.y > 0.2f && ball_.vel.y < 2.0f) {
        const float ideal = count == 1 ? kSetAt : kPassAt;
        const float quality = Clamp(1.25f - flat * 0.4f - std::fabs(ball_.pos.y - ideal) * 0.35f, 0.15f, 1.0f);
        swing_ = 0;
        ++hits_;
        PlayBall(0, true, quality);
        Shout(quality > 0.8f ? "Perfect!" : quality > 0.5f ? "Good" : "Shaky...", 0.7f);
    }
}

void Volleyball::Point(int team, const std::string& why)
{
    phase_ = Phase::Point;
    phaseTime_ = 0.0f;
    assigned_ = -1;
    if (practice_) {
        Shout(why, 1.0f);
        return;
    }
    ++points_[team];
    Shout((team == 0 ? "Your point!  " : "Their point.  ") + why, 1.8f);
    Cheer(team == 0 ? 0.8f : 0.35f);
    for (int i = 0; i < 6; ++i) players_[static_cast<size_t>(i)]->Play(TeamOf(i) == team ? Athlete::Anim::Cheer : Athlete::Anim::Sad, 1.3f);
    if (serving_ != team) ++turn_[team];   // winning back the serve: rotate
    serving_ = team;
}

void Volleyball::MoveBall(float dt)
{
    const Vector3 was = ball_.pos;
    const bool bounced = ball_.Step(dt);
    // The net.
    if ((was.x - Centre.x) * (ball_.pos.x - Centre.x) <= 0 && was.x != ball_.pos.x && std::fabs(ball_.pos.z - Centre.z) < HalfW + 0.6f &&
        ball_.pos.y < NetHigh + ball_.radius && ball_.pos.y > 0.6f) {
        if (ball_.pos.y > NetHigh - 0.06f) {   // clips the tape and trickles over
            ball_.vel.x *= 0.35f;
            ball_.vel.y = 1.4f;
        } else {
            ball_.pos.x = was.x;
            ball_.vel = {-ball_.vel.x * 0.12f, std::min(0.0f, ball_.vel.y * 0.3f), ball_.vel.z * 0.3f};
        }
        Sound(Sfx::Paper, ball_.pos, 0.6f);
        Assign();
    }
    if (!bounced || phase_ != Phase::Rally) return;
    // It touched the ground: in or out?
    const float x = ball_.pos.x - Centre.x, z = ball_.pos.z - Centre.z;
    const bool in = std::fabs(x) < HalfL + 0.06f && std::fabs(z) < HalfW + 0.06f;
    const int ground = x < 0 ? 0 : 1;
    Sound(Sfx::BallBounce, ball_.pos, 0.7f);
    if (in) Point(1 - ground, ground == 1 ? "It's in!" : side_ == 0 && touches_ > 0 ? "It fell on your side." : "You couldn't reach it.");
    else Point(1 - side_, "Out!");
}

void Volleyball::Update(float dt, const SportInput& in)
{
    phaseTime_ += dt;
    if (Over()) {
        Common(dt);
        return;
    }
    if (phase_ == Phase::Serve) {
        // The player at the back serves from behind the line.
        int server = serving_ * 3;
        for (int i = serving_ * 3; i < serving_ * 3 + 3; ++i)
            if ((i % 3 + turn_[serving_]) % 3 == 0) server = i;
        if (practice_) server = 4;
        Athlete& a = *players_[static_cast<size_t>(server)];
        const float s = Side(serving_);
        for (int i = 0; i < 6; ++i) {
            if (i == server) continue;
            Athlete& o = *players_[static_cast<size_t>(i)];
            if (i == 0 && !auto_) You(dt, in);
            else {
                o.GoTo(Home(i), 4.2f, dt);
                o.Face(a.pos, dt, 4);
            }
        }
        const bool yours = server == 0 && !auto_;
        const bool there = a.GoTo({Centre.x + s * (HalfL + 0.5f), 0, Centre.z + (practice_ ? 0.0f : 1.2f)}, 5.5f, dt);
        a.FaceYaw(s < 0 ? -90.0f : 90.0f, dt);
        ball_.pos = Vector3Add(a.pos, {-s * 0.35f, 1.25f, 0});
        bool go = false;
        if (yours) {
            serveAim_ = Clamp(serveAim_ + in.move.x * 4.5f * dt, -4.0f, 4.0f);
            if (in.fire && there) {
                charging_ = true;
                power_ = std::min(1.0f, power_ + dt / 1.1f);
            } else if (charging_) {
                go = true;
                charging_ = false;
            }
        } else if (phaseTime_ > (practice_ ? 1.0f : 1.9f) && there) {
            power_ = Rand(0.45f, 0.8f) + (Rand(0, 1) < 0.07f ? 0.35f : 0.0f);
            serveAim_ = Rand(-3.3f, 3.3f);
            go = true;
        }
        if (go) {
            ball_.pos.y = 2.3f;
            a.Play(Athlete::Anim::Serve, 0.5f);
            const float deep = practice_ ? Rand(3.0f, 6.0f) : 1.8f + power_ * 8.4f;   // power decides how deep it lands
            const Vector3 to{Centre.x - s * deep, 0, Centre.z + serveAim_};
            phase_ = Phase::Rally;
            side_ = serving_;
            touches_ = 3;        // nobody on this side may touch it again
            last_ = server;
            ball_.vel = SportBall::Arc(ball_.pos, to, practice_ ? 4.8f : 4.4f - power_ * 0.9f);
            Sound(Sfx::Thud, ball_.pos, 0.6f, 1.3f);
            rally_ = 1;
            ++balls_;
            Assign();
            power_ = 0.0f;
        }
        Common(dt);
        return;
    }

    if (!auto_) You(dt, in);
    for (int i = auto_ ? 0 : 1; i < 6; ++i) Computer(i, dt);
    // In practice a good hit simply counts, and the next ball comes.
    const int before = hits_;
    MoveBall(dt);
    (void)before;

    if (phase_ == Phase::Point && phaseTime_ > (practice_ ? 0.9f : 2.0f)) {
        if (practice_) {
            if (balls_ >= kPracticeBalls) Finish("Practice over: " + std::to_string(hits_) + " good touches from " + std::to_string(kPracticeBalls) + " balls.");
            else StartServe(1);
        } else {
            const int a = points_[0], b = points_[1];
            if ((a >= Target || b >= Target) && std::abs(a - b) >= 2) {
                const std::string s = std::to_string(a) + " - " + std::to_string(b);
                Finish(a > b ? "You win " + s + "! Longest rally: " + std::to_string(longest_) + " touches." : "You lose " + s + ". So close!");
                Cheer(1.0f);
            } else {
                StartServe(serving_);
            }
        }
    }
    Common(dt);
    for (int i = 0; i < 6; ++i) {   // stay on your side of the net
        Athlete& a = *players_[static_cast<size_t>(i)];
        const float s = Side(TeamOf(i));
        if ((a.pos.x - Centre.x) * s < 0.35f) a.pos.x = Centre.x + s * 0.35f;
        a.pos.x = Clamp(a.pos.x, Centre.x - 11.5f, Centre.x + 11.5f);
        a.pos.z = Clamp(a.pos.z, Centre.z - 6.2f, Centre.z + 6.2f);
    }
}

void Volleyball::Draw(Renderer& r) const
{
    Sport::Draw(r);
    const Vector3 you = players_[0]->pos;
    Arrow(r, {you.x, you.y + 2.05f, you.z}, {120, 255, 150, 255});
    if (phase_ == Phase::Rally && assigned_ >= 0) Ring(r, {landing_.x, 0, landing_.z}, 0.55f, assigned_ == 0 ? Color{120, 255, 150, 255} : Color{255, 255, 255, 255});
    if (phase_ == Phase::Serve && serving_ == 0 && !auto_ && charging_) Ring(r, {Centre.x + 1.8f + power_ * 8.4f, 0, Centre.z + serveAim_}, 0.5f, {255, 220, 110, 255});
}

SportView Volleyball::View() const
{
    const Vector3 p = players_[0]->pos;   // behind your own court, looking at the net
    return {{Lerp(p.x, Centre.x - 4.5f, 0.45f), 0, Lerp(p.z, Centre.z, 0.5f)}, 8.2f, 2.4f, false, 90 * DEG2RAD, -0.24f};
}

SportHud Volleyball::Hud() const
{
    SportHud h;
    h.title = practice_ ? "VOLLEYBALL PRACTICE" : "VOLLEYBALL";
    h.score = practice_ ? "Good touches  " + std::to_string(hits_) : "You  " + std::to_string(points_[0]) + " - " + std::to_string(points_[1]) + "  Computing";
    if (practice_) h.detail = "Ball " + std::to_string(std::min(balls_ + (phase_ == Phase::Serve ? 1 : 0), kPracticeBalls)) + " of " + std::to_string(kPracticeBalls);
    else h.detail = serving_ == 0 ? "Your team serves" : "They serve";
    h.message = message_;
    const bool yourServe = phase_ == Phase::Serve && serving_ == 0 && (0 + turn_[0]) % 3 == 0 && !practice_;
    if (yourServe) {
        h.hint = "Your serve:  A/D aim     Hold left click: power, let go to serve";
        if (charging_) {
            h.meter = power_;
            h.sweetFrom = 0.3f;
            h.sweetTo = 0.82f;
        }
    } else if (phase_ == Phase::Rally && assigned_ == 0) {
        const int count = side_ == 0 ? touches_ : 0;
        h.hint = count == 2 ? "SPIKE!  Run to the ring, Space to jump, then left click (A/D choose the side, S short)"
                 : count == 1 ? "Set it up:  run to the ring, left click when the ball comes down" : "Your ball!  Run to the ring, left click when it is at your arms";
    } else h.hint = "Watch the ball     Space: jump     Left click: pass, set or spike";
    return h;
}
