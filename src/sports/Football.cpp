#include "sports/Football.h"

#include "core/Transform.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace {
const Color kGreen{30, 130, 76, 255}, kOrange{236, 120, 40, 255}, kWhite{240, 240, 236, 255}, kDark{32, 34, 42, 255};
float Flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
Vector3 Dir(Vector3 from, Vector3 to)
{
    const Vector3 d{to.x - from.x, 0, to.z - from.z};
    const float l = Vector3Length(d);
    return l > 0.001f ? Vector3Scale(d, 1.0f / l) : Vector3{0, 0, 1};
}
// Where each outfield player likes to be (fractions of half the field, attacking +X).
const Vector2 kShape[4] = {{0.35f, 0.0f}, {0.05f, -0.55f}, {0.05f, 0.55f}, {-0.45f, 0.0f}};
} // namespace

// ================================================================= football
Football::Football(const TextureBank& t, unsigned seed, float minutes, const std::vector<Recruit>& friends)
    : Sport(t, seed), clock_(minutes * 60.0f), length_(minutes * 60.0f)
{
    for (int i = 0; i < 10; ++i) {
        const bool keeper = Keeper(i);
        const Recruit* pal = i >= 1 && i <= 3 && i - 1 < static_cast<int>(friends.size()) ? &friends[static_cast<size_t>(i - 1)] : nullptr;
        Add(keeper ? (i < 5 ? Color{240, 210, 60, 255} : Color{120, 70, 160, 255}) : i < 5 ? kGreen : kOrange, i < 5 ? kWhite : kDark, pal, i == 0);
    }
    ball_.radius = 0.12f;
    ball_.bounce = 0.6f;
    ball_.roll = 2.6f;
    SetUp(0);
    Shout("Kick-off!", 2.0f);
}

BoundingBox Football::Field() const
{
    return {{Centre.x - HalfL - 2, 0, Centre.z - HalfW - 0.6f}, {Centre.x + HalfL + 2, 3, Centre.z + HalfW + 0.6f}};
}

void Football::SetUp(int team)
{
    phase_ = Phase::Kickoff;
    phaseTime_ = 0.0f;
    kickoff_ = team;
    owner_ = kicker_ = -1;
    power_ = 0.0f;
    charging_ = false;
    ball_.pos = {Centre.x, ball_.radius, Centre.z};
    ball_.vel = {0, 0, 0};
    for (int i = 0; i < 10; ++i) {
        const int team2 = TeamOf(i);
        const float s = Side(team2);
        Vector3 p = GoalOf(team2);
        if (Keeper(i)) p.x += s * 0.8f;
        else {
            const Vector2 h = kShape[i % 5];
            p = {Centre.x - s * (2.5f + (0.35f - h.x) * HalfL * 0.8f), 0, Centre.z + h.y * HalfW};
            if (team2 != team) p.x -= s * 3.5f;   // the others give room at the kick-off
            if (i % 5 == 0 && team2 == team) p = {Centre.x - s * 0.7f, 0, Centre.z};
        }
        players_[static_cast<size_t>(i)]->Place(p, s > 0 ? -90.0f : 90.0f);
        think_[i] = Rand(0, 0.3f);
        steal_[i] = 0.5f;
    }
}

float Football::Nearest(int team, Vector3 p, int* who, bool countYou) const
{
    float best = 1e9f;
    for (int i = team * 5; i < team * 5 + 4; ++i) {
        if (i == 0 && !countYou) continue;
        const float d = Flat(players_[static_cast<size_t>(i)]->pos, p);
        if (d < best) {
            best = d;
            if (who) *who = i;
        }
    }
    return best;
}

void Football::Kick(int i, Vector3 v)
{
    Athlete& a = *players_[static_cast<size_t>(i)];
    a.Play(Athlete::Anim::Kick, 0.4f);
    ball_.vel = v;
    ball_.pos.y = std::max(ball_.pos.y, ball_.radius + 0.02f);
    owner_ = -1;
    kicker_ = i;
    kickTime_ = 0.35f;
    lastTeam_ = TeamOf(i);
    Sound(Sfx::BallBounce, ball_.pos, Clamp(Vector3Length(v) / 18.0f, 0.4f, 1.0f), 0.9f);
}

int Football::BestMate(int from, Vector3 towards) const
{
    const int team = TeamOf(from);
    int best = -1;
    float bestScore = -1e9f;
    const Vector3 at = players_[static_cast<size_t>(from)]->pos;
    for (int i = team * 5; i < team * 5 + 4; ++i) {
        if (i == from) continue;
        const Vector3 p = players_[static_cast<size_t>(i)]->pos, d = Dir(at, p);
        const float dist = Flat(at, p);
        float open = 99.0f;   // how close is an opponent to the line of the pass?
        for (int o = (1 - team) * 5; o < (1 - team) * 5 + 4; ++o) {
            const Vector3 q = players_[static_cast<size_t>(o)]->pos;
            const float along = Clamp((q.x - at.x) * d.x + (q.z - at.z) * d.z, 0.0f, dist);
            open = std::min(open, std::hypot(q.x - at.x - d.x * along, q.z - at.z - d.z * along));
        }
        const float score = (d.x * towards.x + d.z * towards.z) * 6.0f + std::min(open, 4.0f) * 1.2f - std::fabs(dist - 9.0f) * 0.25f;
        if (score > bestScore) { bestScore = score; best = i; }
    }
    return best;
}

void Football::PassTo(int from, int to)
{
    if (to < 0) return;
    const Athlete& m = *players_[static_cast<size_t>(to)];
    const float dist = Flat(ball_.pos, m.pos), speed = Clamp(6.5f + dist * 0.62f, 8.0f, 17.0f);
    const Vector3 lead = Vector3Add(m.pos, Vector3Scale(m.vel, dist / speed * 0.8f));
    const Vector3 d = Dir(ball_.pos, lead);
    Kick(from, {d.x * speed, 0.3f, d.z * speed});
    ++passes_;
}

void Football::You(float dt, const SportInput& in)
{
    Athlete& a = *players_[0];
    const Vector3 go = Steer(in);
    const bool mine = owner_ == 0;
    if (a.Playing() != Athlete::Anim::Slide) a.Run(Vector3Scale(go, in.sprint ? (mine ? 6.0f : 6.9f) : 4.2f), dt, 20.0f);
    const Vector3 look{std::sin(in.camYaw), 0, -std::cos(in.camYaw)};
    if (mine) {
        if (in.fire) {   // hold for power, let go to shoot where you look
            charging_ = true;
            power_ = std::min(1.0f, power_ + dt / 0.9f);
            a.FaceYaw(-in.camYaw * RAD2DEG, dt);
        } else if (charging_) {
            const float s = 9.0f + 16.0f * power_;
            Kick(0, {look.x * s, 0.8f + 4.4f * power_ * power_, look.z * s});
            charging_ = false;
            power_ = 0.0f;
        }
        if (in.action) PassTo(0, BestMate(0, Vector3Length(go) > 0.2f ? go : look));
    } else {
        charging_ = false;
        power_ = 0.0f;
        if (in.action) callForIt_ = true;                   // "Pass!"
        if (in.jump && !a.Busy()) {                         // sliding tackle
            a.Play(Athlete::Anim::Slide, 0.55f);
            a.vel = Vector3Scale(Vector3Length(go) > 0.2f ? go : a.Forward(), 8.0f);
            if (owner_ >= 5 && !Keeper(owner_) && Flat(a.pos, ball_.pos) < 2.1f && Rand(0, 1) < 0.8f) {
                steal_[owner_] = 1.2f;
                kicker_ = owner_;
                kickTime_ = 0.6f;
                owner_ = 0;
                ownTime_ = 0.0f;
                lastTeam_ = 0;
                ++steals_;
                Sound(Sfx::Thud, ball_.pos, 0.5f, 1.3f);
            }
        }
    }
}

void Football::KeeperThink(int i, float dt)
{
    Athlete& k = *players_[static_cast<size_t>(i)];
    const int team = TeamOf(i);
    const Vector3 goal = GoalOf(team);
    const float s = Side(team);
    if (owner_ == i) {   // has it: look up, then play it out
        keeperHold_ -= dt;
        k.Stop(dt);
        k.Face({k.pos.x + s * 5, 0, Centre.z}, dt);
        if (keeperHold_ <= 0.0f) PassTo(i, BestMate(i, {s, 0, 0}));
        return;
    }
    // Is the ball flying at the goal? Then go where it will cross the line.
    const float lineX = goal.x + s * 0.7f, vx = ball_.vel.x;
    float z = goal.z + Clamp(ball_.pos.z - goal.z, -GoalHalf, GoalHalf) * 0.75f;
    float speed = 3.4f;
    if (owner_ < 0 && vx * s < -6.0f) {
        const float t = (lineX - ball_.pos.x) / vx;
        const float cross = ball_.pos.z + ball_.vel.z * t;
        if (t > 0 && t < 1.4f && std::fabs(cross - goal.z) < GoalHalf + 0.8f) {
            z = cross;
            speed = 5.2f;
            if (t < 0.42f && !k.Busy() && std::fabs(cross - k.pos.z) > 0.5f) {
                const bool left = (cross - k.pos.z) * -s > 0;   // seen from the keeper
                k.Play(left ? Athlete::Anim::DiveLeft : Athlete::Anim::DiveRight, 0.8f);
                k.vel.z = Clamp((cross - k.pos.z) / std::max(t, 0.12f), -5.0f, 5.0f);
            }
        }
    }
    // Come out for a loose ball nearby.
    const bool loose = owner_ < 0 && Flat(ball_.pos, goal) < 5.5f && Vector3Length(ball_.vel) < 7.0f;
    if (k.Busy()) return;
    k.GoTo(loose ? ball_.pos : Vector3{lineX, 0, z}, loose ? 5.0f : speed, dt);
    k.Face(ball_.pos, dt);
}

void Football::Think(int i, float dt)
{
    Athlete& a = *players_[static_cast<size_t>(i)];
    const int team = TeamOf(i), slot = i % 5;
    const float s = Side(team);
    const Vector3 theirs = GoalOf(1 - team), ours = GoalOf(team);
    think_[i] -= dt;
    if (a.Playing() == Athlete::Anim::Slide) return;

    if (owner_ == i) {
        int closest = -1;
        const float pressure = Nearest(1 - team, a.pos, &closest, true);
        const float toGoal = Flat(a.pos, theirs);
        if (think_[i] <= 0.0f && ownTime_ > 0.35f) {
            think_[i] = 0.22f;
            const float angle = std::fabs(a.pos.z - Centre.z) / std::max(1.0f, std::fabs(a.pos.x - theirs.x));
            if (toGoal < 13.5f && angle < 1.2f && Rand(0, 1) < 0.5f) {
                const float power = Rand(0.55f, 0.95f), v = 9.0f + 14.0f * power;
                const Vector3 d = Dir(ball_.pos, {theirs.x, 0, Centre.z + Rand(-1, 1) * (GoalHalf + 0.5f)});
                Kick(i, {d.x * v, Rand(0.6f, 4.4f), d.z * v});
                return;
            }
            if (team == 0 && callForIt_) {
                callForIt_ = false;
                PassTo(i, 0);
                return;
            }
            if ((pressure < 1.8f && Rand(0, 1) < 0.5f) || Rand(0, 1) < 0.05f) {
                PassTo(i, BestMate(i, {s, 0, 0}));
                return;
            }
        }
        // Dribble towards goal, curving round whoever is in the way.
        Vector3 d = Dir(a.pos, {theirs.x - s * 4.0f, 0, Centre.z + (a.pos.z - Centre.z) * 0.35f});
        if (pressure < 3.2f && closest >= 0) {
            const Vector3 o = players_[static_cast<size_t>(closest)]->pos, away = Dir(o, a.pos);
            const float ahead = (o.x - a.pos.x) * d.x + (o.z - a.pos.z) * d.z;
            if (ahead > -0.3f) d = Vector3Normalize(Vector3Add(d, Vector3Scale({-d.z * (away.z * d.x - away.x * d.z > 0 ? 1.0f : -1.0f), 0, d.x * (away.z * d.x - away.x * d.z > 0 ? 1.0f : -1.0f)}, 0.8f)));
        }
        a.Run(Vector3Scale(d, pressure < 4.0f ? 5.3f : 4.6f), dt, 16.0f);
        return;
    }

    // Somebody else has the ball, or nobody does.
    int chaser = -1;
    const bool human = team == 0 && !auto_;
    Nearest(team, ball_.pos, &chaser, !human);
    const bool weHaveIt = owner_ >= 0 && TeamOf(owner_) == team;
    if (!weHaveIt && i == chaser) {
        Vector3 to = ball_.pos;
        if (owner_ < 0) to = Vector3Add(ball_.pos, Vector3Scale({ball_.vel.x, 0, ball_.vel.z}, std::min(0.6f, Flat(a.pos, ball_.pos) / 7.0f)));
        a.Run(Vector3Scale(Dir(a.pos, to), 5.9f), dt, 18.0f);
        return;
    }
    // Keep your place in the team, which moves with the ball.
    const Vector2 h = kShape[slot];
    const float push = weHaveIt ? 0.22f : -0.12f;
    Vector3 spot{Centre.x + s * (h.x + push) * HalfL + (ball_.pos.x - Centre.x) * 0.42f, 0,
                 Centre.z + h.y * HalfW + (ball_.pos.z - Centre.z) * 0.25f};
    if (!weHaveIt && slot == 3) spot = Vector3Lerp(ours, ball_.pos, 0.4f);   // the last defender covers the goal
    if (weHaveIt) spot.z += std::sin(time_ * 0.7f + i * 2.0f) * 1.8f;          // look for space
    spot.x = Clamp(spot.x, Centre.x - HalfL + 1.5f, Centre.x + HalfL - 1.5f);
    spot.z = Clamp(spot.z, Centre.z - HalfW + 1.0f, Centre.z + HalfW - 1.0f);
    a.GoTo(spot, Flat(a.pos, spot) > 5 ? 5.4f : 3.6f, dt);
}

void Football::MoveBall(float dt)
{
    kickTime_ -= dt;
    ownTime_ += dt;
    for (float& t : steal_) t -= dt;

    if (owner_ >= 0) {
        Athlete& o = *players_[static_cast<size_t>(owner_)];
        const int team = TeamOf(owner_);
        if (Keeper(owner_)) {
            ball_.pos = Vector3Add(o.pos, Vector3Add(Vector3Scale(o.Forward(), 0.35f), {0, 1.05f, 0}));
            ball_.vel = {0, 0, 0};
            return;
        }
        // Dribbling: little touches ahead of the feet.
        const float speed = std::hypot(o.vel.x, o.vel.z);
        const Vector3 ahead = Vector3Scale(o.Forward(), 0.52f + 0.22f * std::fabs(std::sin(time_ * 7.0f)) * std::min(1.0f, speed / 4.0f));
        const Vector3 want{o.pos.x + ahead.x, ball_.radius, o.pos.z + ahead.z};
        const Vector3 was = ball_.pos;
        ball_.pos = Vector3Lerp(ball_.pos, want, 1.0f - std::exp(-16.0f * dt));
        ball_.pos.y = ball_.radius;
        ball_.vel = Vector3Scale(Vector3Subtract(ball_.pos, was), 1.0f / dt);
        ball_.turn += speed * dt / ball_.radius * RAD2DEG;
        // Opponents try to take it.
        for (int i = (1 - team) * 5; i < (1 - team) * 5 + 4; ++i) {
            if (i == 0 && !auto_) continue;   // you tackle with Space
            if (steal_[i] > 0 || ownTime_ < (owner_ == 0 && !auto_ ? 1.0f : 0.6f) || Flat(players_[static_cast<size_t>(i)]->pos, ball_.pos) > 0.95f) continue;
            steal_[i] = 0.9f;
            if (Rand(0, 1) > (owner_ == 0 && !auto_ ? 0.24f : 0.42f)) continue;
            kicker_ = owner_;
            kickTime_ = 0.7f;
            steal_[owner_] = 1.0f;
            owner_ = i;
            ownTime_ = 0.0f;
            lastTeam_ = 1 - team;
            ++steals_;
            Sound(Sfx::Thud, ball_.pos, 0.4f, 1.4f);
            break;
        }
        return;
    }

    if (ball_.Step(dt)) Sound(Sfx::BallBounce, ball_.pos, 0.5f);
    // The fence all round, and the goals in it.
    const float x = ball_.pos.x - Centre.x, z = ball_.pos.z - Centre.z, r = ball_.radius;
    if (std::fabs(x) > HalfL - r) {
        if (std::fabs(z) < GoalHalf && ball_.pos.y < GoalHigh) {
            if (std::fabs(x) > HalfL + 0.2f) {   // GOAL
                const int team = x > 0 ? 0 : 1;
                ++goals_[team];
                phase_ = Phase::Goal;
                phaseTime_ = 0.0f;
                Shout(team == 0 ? "GOAL!" : "They score.", 2.6f);
                Cheer(team == 0 ? 1.0f : 0.5f);
                for (int i = 0; i < 10; ++i) {
                    players_[static_cast<size_t>(i)]->Play(TeamOf(i) == team ? Athlete::Anim::Cheer : Athlete::Anim::Sad, 2.6f);
                }
                return;
            }
        } else if (x * ball_.vel.x > 0) {
            ball_.vel.x *= -0.55f;
            ball_.pos.x = Centre.x + (x > 0 ? 1.0f : -1.0f) * (HalfL - r);
            Sound(Sfx::CanHit, ball_.pos, 0.4f, 0.6f);
        }
    }
    if (std::fabs(z) > HalfW - r && z * ball_.vel.z > 0) {
        ball_.vel.z *= -0.6f;
        ball_.pos.z = Centre.z + (z > 0 ? 1.0f : -1.0f) * (HalfW - r);
        Sound(Sfx::CanHit, ball_.pos, 0.4f, 0.6f);
    }
    // Who gets to it?
    const float fast = Vector3Length(ball_.vel);
    for (int i = 0; i < 10; ++i) {
        if (i == kicker_ && kickTime_ > 0) continue;
        Athlete& a = *players_[static_cast<size_t>(i)];
        const bool keeper = Keeper(i);
        const bool diving = a.Playing() == Athlete::Anim::DiveLeft || a.Playing() == Athlete::Anim::DiveRight;
        const float reach = keeper ? (diving ? 1.05f : 0.72f) : 0.72f;
        if (Flat(a.pos, ball_.pos) > reach || ball_.pos.y > (keeper ? 2.2f : 1.1f)) continue;
        if (keeper ? (fast > 17.0f && Rand(0, 1) < 0.35f) : fast > 13.0f) {   // too hard to hold: it comes off them
            if (i == kicker_) continue;
            ball_.vel = {-ball_.vel.x * 0.3f + Rand(-2, 2), Rand(0.5f, 2.5f), ball_.vel.z * 0.5f + Rand(-3, 3)};
            kicker_ = i;
            kickTime_ = 0.5f;
            Sound(Sfx::Thud, ball_.pos, 0.6f, 1.2f);
            if (keeper) Shout("Parried!", 1.0f);
            return;
        }
        if (keeper && fast > 8.0f && lastTeam_ != TeamOf(i)) {
            Shout("Saved!", 1.2f);
            Cheer(0.4f);
        }
        owner_ = i;
        ownTime_ = 0.0f;
        keeperHold_ = 1.1f;
        lastTeam_ = TeamOf(i);
        if (i == 0) callForIt_ = false;
        return;
    }
}

void Football::Update(float dt, const SportInput& in)
{
    if (Over()) {
        Common(dt);
        return;
    }
    phaseTime_ += dt;
    if (phase_ == Phase::Kickoff) {
        for (auto& a : players_) {
            a->Stop(dt);
            a->Face(ball_.pos, dt);
        }
        if (phaseTime_ > 1.4f) {
            phase_ = Phase::Play;
            owner_ = kickoff_ * 5;
            ownTime_ = 0.0f;
            Sound(Sfx::Horn, ball_.pos, 0.25f, 2.2f);
        }
    } else if (phase_ == Phase::Goal) {
        ball_.vel = Vector3Scale(ball_.vel, 0.9f);
        ball_.Step(dt);
        for (auto& a : players_) a->Stop(dt);
        if (phaseTime_ > 2.8f) SetUp(ball_.pos.x > Centre.x ? 1 : 0);
    } else {
        clock_ -= dt;
        if (auto_) Think(0, dt);
        else You(dt, in);
        for (int i = 1; i < 10; ++i)
            if (Keeper(i)) KeeperThink(i, dt);
            else Think(i, dt);
        MoveBall(dt);
        if (clock_ <= 0.0f) {
            Sound(Sfx::Horn, ball_.pos, 0.35f, 2.0f);
            const std::string score = std::to_string(goals_[0]) + " - " + std::to_string(goals_[1]);
            Finish(goals_[0] > goals_[1] ? "You win " + score + "! What a match." : goals_[0] < goals_[1] ? "You lose " + score + ". Rematch?" : "A draw, " + score + ".");
            for (int i = 0; i < 10; ++i)
                players_[static_cast<size_t>(i)]->Play(goals_[TeamOf(i)] > goals_[1 - TeamOf(i)] ? Athlete::Anim::Cheer : Athlete::Anim::Sad, 4.0f);
        }
    }
    Common(dt);
    for (auto& a : players_) {   // stay on the field, and out of each other
        a->pos.x = Clamp(a->pos.x, Centre.x - HalfL + 0.3f, Centre.x + HalfL - 0.3f);
        a->pos.z = Clamp(a->pos.z, Centre.z - HalfW + 0.3f, Centre.z + HalfW - 0.3f);
        for (auto& b : players_) {
            if (a.get() >= b.get()) continue;
            const float d = Flat(a->pos, b->pos);
            if (d > 0.55f || d < 0.001f) continue;
            const Vector3 push = Vector3Scale(Dir(b->pos, a->pos), (0.55f - d) / 2);
            a->pos = Vector3Add(a->pos, push);
            b->pos = Vector3Subtract(b->pos, push);
        }
    }
}

void Football::Draw(Renderer& r) const
{
    Sport::Draw(r);
    const Vector3 you = players_[0]->pos;
    Arrow(r, {you.x, you.y + 2.05f, you.z}, {120, 255, 150, 255});
    if (owner_ != 0) Arrow(r, {ball_.pos.x, ball_.pos.y + 0.5f, ball_.pos.z}, {255, 230, 110, 255});
}

SportView Football::View() const { return {Vector3Lerp(players_[0]->pos, ball_.pos, 0.18f), 8.5f, 2.3f, true, 0, 0}; }

SportHud Football::Hud() const
{
    SportHud h;
    h.title = "FIVE-A-SIDE FOOTBALL";
    h.score = "You  " + std::to_string(goals_[0]) + " - " + std::to_string(goals_[1]) + "  Computing";
    const int left = static_cast<int>(std::max(0.0f, std::ceil(clock_)));
    h.clock = TextFormat("%d:%02d", left / 60, left % 60);
    h.message = message_;
    if (owner_ == 0) {
        h.hint = "Hold left click: shoot where you look     E: pass     Shift: sprint";
        if (charging_) h.meter = power_;
    } else if (owner_ > 0 && owner_ < 5) h.hint = "E: call for a pass     Find some space!";
    else h.hint = "Space: sliding tackle     Shift: sprint     Get the ball!";
    return h;
}

// ================================================================ penalties
Penalties::Penalties(const TextureBank& t, unsigned seed) : Sport(t, seed)
{
    Add(kGreen, kWhite, nullptr, true);                     // you
    Add(kOrange, kDark);                                    // the other side
    ball_.radius = 0.12f;
    ball_.bounce = 0.55f;
    NextKick();
    Shout("Penalty shootout!", 2.0f);
}

void Penalties::NextKick()
{
    step_ = Step::Aim;
    stepTime_ = 0.0f;
    charging_ = false;
    power_ = 0.0f;
    dive_ = 0;
    dived_ = judged_ = false;
    aim_ = {0.0f, 1.1f};
    ball_.pos = {Goal.x, ball_.radius, Goal.z - Spot};
    ball_.vel = ball_.curve = {0, 0, 0};
    Athlete& kicker = *players_[yourShot_ ? 0 : 1];
    Athlete& keeper = *players_[yourShot_ ? 1 : 0];
    kicker.Place({Goal.x - 0.9f, 0, Goal.z - Spot - 2.6f}, 180 - 15.0f);
    keeper.Place({Goal.x, 0, Goal.z - 0.3f}, 0);
}

void Penalties::Shoot(float x, float y, float speed)
{
    // Solve the flight so that it crosses the goal line exactly at (x, y).
    target_ = {x, y};
    shotSpeed_ = speed;
    arrive_ = Spot / speed;
    ball_.vel = {x / arrive_, (y - ball_.radius + 0.5f * 9.81f * arrive_ * arrive_) / arrive_, speed};
    ball_.drag = 0.0f;
    step_ = Step::Flight;
    stepTime_ = 0.0f;
    Sound(Sfx::BallBounce, ball_.pos, 1.0f, 0.8f);
}

void Penalties::Judge()
{
    judged_ = true;
    const int side = yourShot_ ? 0 : 1;
    const Athlete& keeper = *players_[yourShot_ ? 1 : 0];
    const bool in = std::fabs(target_.x) < GoalHalf - 0.08f && target_.y < GoalHigh - 0.08f;
    // The keeper covers a lying body's length when diving, or arm's reach standing.
    const float dx = std::fabs(Goal.x + target_.x - keeper.pos.x), low = dive_ ? 1.9f : 2.3f;
    const bool saved = in && dx < (dive_ ? 1.0f : 0.62f) && target_.y < low;
    ++taken_[side];
    const bool goal = in && !saved;
    if (goal) {
        ++scored_[side];
        Shout(yourShot_ ? "GOAL!" : "They score.", 1.8f);
        Cheer(yourShot_ ? 1.0f : 0.4f);
    } else if (saved) {
        ball_.vel = {Rand(-3, 3), 2.0f, -4.0f};
        Shout(yourShot_ ? "Saved by the keeper!" : "WHAT A SAVE!", 1.8f);
        Sound(Sfx::Thud, ball_.pos, 0.9f);
        Cheer(yourShot_ ? 0.3f : 1.0f);
    } else {
        Shout(target_.y >= GoalHigh - 0.08f ? "Over the bar!" : "Wide!", 1.8f);
    }
    marks_[side] += goal ? "O " : "X ";
    players_[static_cast<size_t>(side)]->Play(goal ? Athlete::Anim::Cheer : Athlete::Anim::Sad, 1.8f);
    step_ = Step::After;
    stepTime_ = 0.0f;
}

void Penalties::Update(float dt, const SportInput& in)
{
    stepTime_ += dt;
    Athlete& kicker = *players_[yourShot_ ? 0 : 1];
    Athlete& keeper = *players_[yourShot_ ? 1 : 0];
    const Vector3 spot{Goal.x, 0, Goal.z - Spot};
    if (Over()) {
        Common(dt);
        return;
    }
    switch (step_) {
    case Step::Aim:
        kicker.Stop(dt);
        // The keeper bounces about on the line.
        keeper.GoTo({Goal.x + std::sin(time_ * 2.2f) * 0.5f, 0, Goal.z - 0.3f}, 1.6f, dt);
        keeper.FaceYaw(0, dt);
        if (yourShot_ && !auto_) {
            aim_.x = Clamp(aim_.x - in.look.x * 0.006f - in.move.x * 2.5f * dt, -GoalHalf - 0.6f, GoalHalf + 0.6f);
            aim_.y = Clamp(aim_.y - in.look.y * 0.006f + in.move.y * 2.0f * dt, 0.15f, GoalHigh + 0.5f);
            if (in.fire) {
                charging_ = true;
                power_ = std::min(1.0f, power_ + dt / 1.0f);
            } else if (charging_) {
                step_ = Step::RunUp;
                stepTime_ = 0.0f;
            }
        } else if (stepTime_ > 1.6f) {
            aim_ = {Rand(-1, 1) * (GoalHalf - 0.2f), Rand(0.2f, 1.9f)};
            power_ = Rand(0.5f, 0.9f);
            step_ = Step::RunUp;
            stepTime_ = 0.0f;
        }
        break;
    case Step::RunUp: {
        const bool there = kicker.GoTo({spot.x - 0.2f, 0, spot.z - 0.45f}, 4.6f, dt);
        if (!there && stepTime_ < 1.5f) break;
        kicker.Play(Athlete::Anim::Kick, 0.45f);
        // More power is faster but wilder; too much goes over the bar.
        const float wild = 0.12f + std::max(0.0f, power_ - 0.75f) * 2.2f;
        const float lift = std::max(0.0f, power_ - 0.85f) * 6.0f;
        Shoot(aim_.x + Gauss(wild), std::max(0.13f, aim_.y + Gauss(wild * 0.6f) + lift), 13.0f + 12.0f * power_);
        // The keeper reads it, or guesses.
        if (yourShot_ || auto_) {
            const bool reads = Rand(0, 1) < 0.4f;
            dive_ = reads ? (std::fabs(target_.x) < 0.7f ? 0 : target_.x > 0 ? 1 : -1) : static_cast<int>(Rand(0, 2.99f)) - 1;
            diveAt_ = reads ? Rand(0.12f, 0.24f) : 0.02f;
            diveReach_ = reads ? Clamp(std::fabs(target_.x) + Gauss(0.35f), 0.8f, 2.4f) : Rand(1.3f, 2.4f);
        }
        break;
    }
    case Step::Flight: {
        if (!yourShot_ && !auto_ && !dived_ && (in.move.x != 0.0f || in.jump)) {   // you are in goal
            dive_ = in.move.x == 0.0f ? 0 : in.move.x < 0 ? -1 : 1;                // the camera looks out from behind the goal
            diveAt_ = stepTime_;
            diveReach_ = 2.2f;
        }
        if (!dived_ && dive_ != 0 && stepTime_ >= diveAt_) {
            dived_ = true;
            keeper.Play(dive_ > 0 ? Athlete::Anim::DiveRight : Athlete::Anim::DiveLeft, 1.1f);
        }
        if (dived_) {
            const float want = Goal.x + dive_ * diveReach_;
            keeper.vel.x = Clamp((want - keeper.pos.x) * 9.0f, -5.6f, 5.6f);
        } else {
            keeper.Stop(dt);
        }
        kicker.Stop(dt);
        ball_.Step(dt);
        if (!judged_ && ball_.pos.z >= Goal.z - 0.25f) Judge();
        break;
    }
    case Step::After:
        kicker.Stop(dt);
        keeper.Stop(dt);
        ball_.Step(dt);
        if (ball_.pos.z > Goal.z + 1.6f && std::fabs(ball_.pos.x - Goal.x) < GoalHalf) {   // the net
            ball_.pos.z = Goal.z + 1.6f;
            ball_.vel = {0, std::min(0.0f, ball_.vel.y), 0};
        }
        if (stepTime_ < 2.0f) break;
        yourShot_ = !yourShot_;
        {   // best of five, then sudden death
            const int a = scored_[0], b = scored_[1], ta = taken_[0], tb = taken_[1];
            const bool early = (ta <= 5 && tb <= 5) && (a > b + (5 - tb) || b > a + (5 - ta));
            const bool sudden = ta >= 5 && tb >= 5 && ta == tb && a != b;
            if (early || sudden) {
                const std::string s = std::to_string(a) + " - " + std::to_string(b);
                Finish(a > b ? "You win the shootout " + s + "!" : "You lose the shootout " + s + ".");
                players_[0]->Play(a > b ? Athlete::Anim::Cheer : Athlete::Anim::Sad, 4.0f);
                Cheer(1.0f);
                break;
            }
        }
        NextKick();
        break;
    }
    Common(dt);
}

void Penalties::Draw(Renderer& r) const
{
    Sport::Draw(r);
    if (yourShot_ && step_ == Step::Aim && !Over()) {   // the aiming mark on the goal
        const Vector3 at{Goal.x + aim_.x, aim_.y, Goal.z - 0.1f};
        const Surface glow{nullptr, {1, 1}, 1.0f, 1.4f, 1.0f, false};
        for (int i = 0; i < 12; ++i) {
            const float a = i * 30.0f;
            r.Draw(Shape::Cube, xf::Compose({at.x + std::cos(a * DEG2RAD) * 0.22f, at.y + std::sin(a * DEG2RAD) * 0.22f, at.z}, {0.03f, 0.11f, 0.03f}, {0, 0, a}), {255, 90, 70, 255}, glow);
        }
        r.Draw(Shape::Sphere, xf::Compose(at, {0.04f, 0.04f, 0.04f}), WHITE, glow);
    }
}

SportView Penalties::View() const
{
    if (yourShot_) return {{Goal.x - 0.9f, 0, Goal.z - Spot - 1.0f}, 5.0f, 1.7f, false, 180 * DEG2RAD, -0.08f};
    return {{Goal.x, 0, Goal.z - 0.8f}, 4.2f, 2.1f, false, 0.0f, -0.2f};   // from behind your goal
}

SportHud Penalties::Hud() const
{
    SportHud h;
    h.title = "PENALTY SHOOTOUT";
    h.score = "You  " + std::to_string(scored_[0]) + " - " + std::to_string(scored_[1]) + "  Computing";
    h.detail = "You: " + marks_[0] + "     Them: " + marks_[1];
    h.message = message_;
    if (yourShot_) {
        h.hint = "Mouse: aim     Hold left click: power, let go to shoot     Too much power flies over";
        if (charging_ && step_ == Step::Aim) {
            h.meter = power_;
            h.sweetFrom = 0.55f;
            h.sweetTo = 0.82f;
        }
    } else {
        h.hint = "You are in goal!  Press A or D to dive when the ball is kicked, Space to stay in the middle";
    }
    return h;
}
