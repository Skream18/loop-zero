#include "sports/Cricket.h"

#include "core/Transform.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kBatZ = 5.1f;             // where bat meets ball
constexpr float kRunSpeed = 6.3f;
constexpr int kPracticeBalls = 12, kFieldingBalls = 8;
const char* kStyles[4] = {"Fast", "Swing", "Off spin", "Leg spin"};
float Flat(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }
} // namespace

Cricket::Cricket(const TextureBank& t, unsigned seed, Mode mode, const std::vector<Recruit>& friends) : Sport(t, seed), mode_(mode), friends_(friends)
{
    ball_.radius = 0.055f;
    ball_.bounce = 0.5f;
    ball_.roll = 4.2f;
    ball_.drag = 0.12f;
    batting_ = mode == Mode::Batting ? 0 : mode == Mode::Match ? static_cast<int>(rng_() % 2) : 1;
    Teams();
    NextBall();
    if (mode == Mode::Match) Shout(YouBat() ? "You win the toss and bat first" : "They bat first. You bowl!", 2.6f);
    else Shout(mode == Mode::Batting ? "Batting practice" : mode == Mode::Bowling ? "Bowling practice" : "Fielding practice", 2.2f);
}

Vector3 Cricket::Place(int i) const
{
    switch (i) {
    case Bowler: return {1.1f, 0, -22.0f};
    case Keeper: return {0.25f, 0, 10.5f};
    case 2: return {19, 0, -4};      // cover
    case 3: return {15, 0, -29};     // long off
    case 4: return {-17, 0, -27};    // long on
    case 5: return {-21, 0, 1};      // midwicket
    default: return {13, 0, 25};     // third man
    }
}

void Cricket::Teams()
{
    players_.clear();
    const Color green{20, 110, 62, 255}, gold{236, 196, 60, 255}, dark{26, 60, 44, 255};
    const bool yours = YouBat();
    for (int i = 0; i < Fielders; ++i) {   // the fielding side
        const bool you = !yours && i == Bowler;
        const Recruit* pal = !yours && i >= 2 && i - 2 < static_cast<int>(friends_.size()) ? &friends_[static_cast<size_t>(i - 2)] : nullptr;
        Add(yours ? gold : green, dark, pal, you).Place(Place(i), 180);
    }
    for (int i = 0; i < 2; ++i) {
        const Recruit* pal = yours && i == 1 && !friends_.empty() ? &friends_[0] : nullptr;
        Athlete& a = Add(yours ? green : gold, dark, pal, yours && i == 0);
        a.HoldBat(true);
    }
    Add({240, 240, 236, 255}, {30, 30, 34, 255}).Place({-1.4f, 0, StumpN - 1.6f}, 180);   // the umpire
    strikerEnd_ = true;
}

std::string Cricket::OversText(const Innings& i) const { return std::to_string(i.balls / 6) + "." + std::to_string(i.balls % 6); }

// ------------------------------------------------------------------ one ball
void Cricket::NextBall()
{
    phase_ = Phase::Ready;
    phaseTime_ = flight_ = power_ = 0.0f;
    charging_ = noBall_ = wide_ = pitched_ = swung_ = judged_ = loft_ = bounced_ = hitBall_ = thrown_ = running_ = isOut_ = counted_ = false;
    chaser_ = holder_ = catcher_ = -1;
    runs_ = 0;
    shot_ = Shot::None;
    ballText_.clear();
    ball_.curve = ball_.vel = {0, 0, 0};
    for (int i = 0; i < Fielders; ++i) P(i).Place(Place(i), i == Keeper ? 0.0f : 180.0f);
    for (int i = 2; i < Fielders; ++i) P(i).Place(Place(i), std::atan2(-(0 - Place(i).x), -(StrikeZ - Place(i).z)) * RAD2DEG);
    // Whoever is at the batting end faces the next ball.
    const int face = strikerEnd_ ? Striker : NonStriker, other = strikerEnd_ ? NonStriker : Striker;
    P(face).Place({-0.45f, 0, StrikeZ}, -62);
    P(other).Place({1.3f, 0, BowlZ - 0.6f}, 180);
    P(Keeper).Play(Athlete::Anim::Crouch, 60.0f);
    ball_.pos = P(Bowler).HandPosition();
    if (!YouBat()) aim_ = {0.1f, 2.2f};

    if (mode_ == Mode::Fielding) {   // the coach hits the ball to you straight away
        phase_ = Phase::Live;
        hitBall_ = true;
        liveTime_ = 0.0f;
        ball_.pos = {0, 0.9f, kBatZ};
        const float a = Rand(-PI, PI), v = Rand(12, 19), up = Rand(0, 1) < 0.65f ? Rand(8, 12) : Rand(1, 3);
        ball_.vel = {std::sin(a) * v, up, -std::cos(a) * v};
        P(face).Play(Athlete::Anim::Swing, 0.5f);
        Sound(Sfx::StoneHit, ball_.pos, 1.0f, 0.7f);
        float best = 1e9f;
        const Vector3 land = ball_.Landing(1.0f);
        for (int i = 2; i < Fielders; ++i)
            if (const float d = Flat(P(i).pos, land); d < best) { best = d; chaser_ = i; }
    }
}

void Cricket::Release()
{
    phase_ = Phase::Flight;
    phaseTime_ = flight_ = 0.0f;
    const bool human = !YouBat() && !auto_;
    if (!human) {   // the computer picks a ball
        style_ = static_cast<Style>(rng_() % 4);
        aim_ = {Rand(-0.45f, 0.5f), Rand(-1.5f, 4.2f)};
        power_ = Rand(0.35f, 0.9f);
        noBall_ = Rand(0, 1) < 0.03f;
        if (Rand(0, 1) < 0.04f) aim_.x = 1.5f;
    }
    const bool spin = style_ == Style::OffSpin || style_ == Style::LegSpin;
    speed_ = spin ? Lerp(10.5f, 14.0f, power_) : Lerp(14.0f, 20.0f, power_) - (style_ == Style::Swing ? 1.5f : 0.0f);
    // After pitching it turns (spin) or keeps its line; swing bends it in the air.
    const float turn = style_ == Style::OffSpin ? -0.42f : style_ == Style::LegSpin ? 0.42f : Rand(-0.06f, 0.06f);
    line_ = aim_.x + turn;
    // Short balls rise, full ones stay low.
    stumpHeight_ = Clamp(1.35f - (aim_.y + 2.5f) * 0.17f + Rand(-0.08f, 0.08f), 0.12f, 1.5f);

    ball_.pos = {0.35f, 2.15f, BowlZ + 0.4f};
    const float t = (aim_.y - ball_.pos.z) / speed_, bend = style_ == Style::Swing ? (Rand(0, 1) < 0.5f ? -2.6f : 2.6f) : 0.0f;
    ball_.curve = {bend, 0, 0};
    ball_.vel = {(aim_.x - ball_.pos.x) / t - 0.5f * bend * t, (ball_.radius - ball_.pos.y + 0.5f * 9.81f * t * t) / t, speed_};
    const float after = speed_ * 0.86f;
    arrive_ = t + (kBatZ - aim_.y) / after;
    P(Bowler).Play(Athlete::Anim::Bowl, 0.6f);
    Sound(Sfx::Whoosh, ball_.pos, 0.6f, 1.2f);

    const bool computerBats = !YouBat() || auto_;
    if (computerBats) {   // it decides now: which shot, and how well it will be timed
        const bool good = aim_.y > -0.6f && aim_.y < 2.4f && std::fabs(line_) < 0.4f;
        float sigma = 0.052f + (good ? 0.036f : 0.0f) + (spin ? 0.025f : 0.0f) + (power_ > 0.75f ? 0.015f : 0.0f);
        const float r = Rand(0, 1);
        shot_ = std::fabs(line_) > 0.95f ? Shot::None : line_ > 0.35f ? Shot::Off : line_ < -0.25f ? Shot::Leg : good && r < 0.35f ? Shot::Block : r < 0.6f ? Shot::Straight : r < 0.8f ? Shot::Leg : Shot::Off;
        loft_ = shot_ != Shot::Block && Rand(0, 1) < (good ? 0.1f : 0.26f);
        if (loft_) sigma += 0.015f;
        swingAt_ = arrive_ + Gauss(sigma);
    }
}

// You press the button: the bat arrives a moment later.
void Cricket::Swing(Shot shot, bool loft)
{
    if (swung_) return;
    swung_ = true;
    shot_ = shot;
    loft_ = loft;
    swingAt_ = flight_ + 0.12f;
    P(strikerEnd_ ? Striker : NonStriker).Play(shot == Shot::Block ? Athlete::Anim::Block : Athlete::Anim::Swing, 0.5f);
}

void Cricket::ReachedBat()
{
    judged_ = true;
    if (shot_ == Shot::None || (YouBat() && !auto_ && !swung_)) return;       // left alone
    const float error = swingAt_ - arrive_;                                      // + = late
    const float reach = shot_ == Shot::Block ? 0.18f : 0.13f;
    if (std::fabs(error) > reach || std::fabs(line_) > 1.25f) return;            // missed it
    Hit(shot_, error, loft_);
}

void Cricket::Hit(Shot shot, float error, bool loft)
{
    const float off = std::fabs(error);
    hitBall_ = true;
    phase_ = Phase::Live;
    phaseTime_ = liveTime_ = 0.0f;
    bounced_ = false;
    ball_.curve = {0, 0, 0};
    ball_.pos = {Clamp(line_, -0.8f, 0.8f), std::max(0.2f, ball_.pos.y), kBatZ};
    // 0 degrees is straight back past the bowler, + is the off side (+X).
    float angle = shot == Shot::Leg ? -68.0f : shot == Shot::Off ? 62.0f : shot == Shot::Block ? Rand(-25, 25) : 0.0f;
    angle += error * 260.0f + Gauss(6.0f);   // early goes to leg, late goes to off
    float speed, up;
    if (shot == Shot::Block) {
        speed = Rand(3, 6);
        up = 0.3f;
        Shout("Solid defence", 0.9f);
    } else if (off < 0.04f) {
        speed = Rand(24, 29);
        up = loft ? Rand(11.5f, 14.0f) : Rand(1.0f, 3.2f);
        Shout(loft ? "What a strike!" : "Perfect timing!", 1.2f);
    } else if (off < 0.09f) {
        speed = Rand(15, 22);
        up = loft ? Rand(8.5f, 12.0f) : Rand(1.0f, 4.0f);
        Shout(error < 0 ? "A little early" : "A little late", 1.0f);
    } else {   // an edge
        speed = Rand(9, 14);
        up = Rand(2.5f, 6.5f);
        angle = error > 0 ? Rand(130, 172) : Rand(-160, -110);
        Shout("Edged!", 1.0f);
    }
    const float a = angle * DEG2RAD;
    ball_.vel = {std::sin(a) * speed, up, -std::cos(a) * speed};
    Sound(Sfx::StoneHit, ball_.pos, off < 0.05f ? 1.0f : 0.6f, 0.62f);
    if (off < 0.05f && shot != Shot::Block) Cheer(0.4f);

    // The nearest fielder goes for it.
    SecondsToField(&chaser_);
    runs_ = 0;
}

// The fielder who can be at the ball first, and how long that takes.
float Cricket::SecondsToField(int* who) const
{
    float best = 99.0f;
    SportBall b = ball_;
    for (float t = 0.0f; t < 7.0f; t += 0.1f) {
        for (int s = 0; s < 4; ++s) b.Step(0.025f);
        if (b.pos.y > 2.3f) continue;
        for (int i = 0; i < Fielders; ++i) {
            const float need = std::max(0.0f, Flat(P(i).pos, b.pos) - 0.8f) / 6.2f + 0.25f;
            if (need <= t) {
                if (who) *who = i;
                return t;
            }
        }
    }
    int near = 2;
    for (int i = 0; i < Fielders; ++i) {
        const float d = Flat(P(i).pos, b.pos);
        if (d / 6.2f + 1 < best) { best = d / 6.2f + 1; near = i; }
    }
    if (who) *who = near;
    return best;
}

// ------------------------------------------------------- the ball is in play
void Cricket::Running(float dt, const SportInput& in)
{
    if (mode_ == Mode::Fielding || mode_ == Mode::Bowling || !hitBall_ || isOut_) return;
    Athlete& a = P(Striker);
    Athlete& b = P(NonStriker);
    const float zA = strikerEnd_ ? BowlZ : StrikeZ, zB = strikerEnd_ ? StrikeZ : BowlZ;   // where each is heading
    const bool human = YouBat() && !auto_;
    if (!running_) {
        bool go = human && in.action;
        if (!human && liveTime_ > 0.35f && !thrown_ && holder_ < 0) {   // is there time for a run?
            const float left = SecondsToField(nullptr), throwIn = 1.1f;
            go = left + throwIn > (StrikeZ - BowlZ) / kRunSpeed + 0.45f;
        }
        const bool dead = holder_ == Keeper || holder_ == Bowler;
        if (go && !dead && shot_ != Shot::None) {
            running_ = true;
            if (human) Sound(Sfx::Whoosh, a.pos, 0.3f, 1.5f);
        } else {
            a.Stop(dt);
            b.Stop(dt);
            return;
        }
    }
    const bool one = a.GoTo({-1.1f, 0, zA}, kRunSpeed, dt) || std::fabs(a.pos.z - zA) < 0.4f;
    const bool two = b.GoTo({1.2f, 0, zB}, kRunSpeed, dt) || std::fabs(b.pos.z - zB) < 0.4f;
    if (one && two) {
        running_ = false;
        strikerEnd_ = !strikerEnd_;
        ++runs_;
    }
}

void Cricket::ThrowIn(int from, bool keeperEnd)
{
    Athlete& f = P(from);
    const Vector3 to = keeperEnd ? Vector3{0.1f, 0.9f, StumpS + 0.35f} : Vector3{0.1f, 0.9f, StumpN - 0.35f};
    f.Play(Athlete::Anim::Throw, 0.35f);
    ball_.pos = {f.pos.x, 1.8f, f.pos.z};
    const float d = Flat(ball_.pos, to);
    ball_.vel = SportBall::Arc(ball_.pos, to, 1.9f + d * 0.055f);
    ball_.curve = {0, 0, 0};
    holder_ = -1;
    thrown_ = true;
    bounced_ = true;
    throwToKeeper_ = keeperEnd;
    Sound(Sfx::Whoosh, ball_.pos, 0.7f);
    ++returned_;
}

// The ball arrives at one end: is anybody short of the crease?
void Cricket::StumpsHit(bool keeperEnd)
{
    Sound(Sfx::CanHit, ball_.pos, 0.6f, 0.7f);
    holder_ = keeperEnd ? Keeper : Bowler;
    if (running_ && mode_ == Mode::Match) {
        const Athlete& a = P(Striker);
        const Athlete& b = P(NonStriker);
        // Who is running towards this end?
        const bool aComes = (strikerEnd_ ? BowlZ : StrikeZ) == (keeperEnd ? StrikeZ : BowlZ);
        const float z = (aComes ? a : b).pos.z;
        const bool home = keeperEnd ? z > StrikeZ - 0.4f : z < BowlZ + 0.4f;
        if (!home) {
            Out("RUN OUT!");
            return;
        }
        ++runs_;   // made it in time
        running_ = false;
        strikerEnd_ = !strikerEnd_;
    }
    EndBall("");
}

void Cricket::FieldBall(float dt, const SportInput& in)
{
    const bool human = !YouBat() && !auto_ && chaser_ >= 0;
    const bool fireNow = in.fire && !fireWas_;
    fireWas_ = in.fire;
    if (in.action || fireNow) catchWindow_ = 0.45f;
    catchWindow_ -= dt;

    for (int i = 0; i < Fielders; ++i) {
        Athlete& f = P(i);
        if (i == chaser_ || i == holder_) continue;
        Vector3 to = Place(i);
        if (i == Keeper) to = {0.2f, 0, StumpS + 0.7f};           // ready for the throw
        if (i == Bowler) to = {0.3f, 0, StumpN - 0.7f};
        f.GoTo(to, 5.2f, dt);
        f.Face(ball_.pos, dt);
    }

    if (holder_ >= 0) {   // somebody has it
        Athlete& f = P(holder_);
        holdTime_ += dt;
        ball_.pos = Vector3Add(f.pos, {0, 1.15f, 0});
        ball_.vel = {0, 0, 0};
        const bool yours = human && holder_ == chaser_;
        if (yours) f.Run(Vector3Scale(Steer(in), 3.0f), dt);
        else f.Stop(dt);
        f.Face(throwToKeeper_ ? Vector3{0, 0, StumpS} : Vector3{0, 0, StumpN}, dt);
        if (holder_ == Keeper || holder_ == Bowler) {
            StumpsHit(holder_ == Keeper);
            return;
        }
        if (yours ? (holdTime_ > 0.15f && (fireNow || in.action)) || holdTime_ > 2.5f : holdTime_ > 0.32f) {
            bool keeperEnd = yours ? !in.action : Flat(f.pos, {0, 0, StumpS}) < Flat(f.pos, {0, 0, StumpN}) + 4.0f;
            if (yours && holdTime_ > 2.5f) keeperEnd = true;
            ThrowIn(holder_, keeperEnd);
        }
        return;
    }
    if (thrown_) {
        const Vector3 end{0, 0, throwToKeeper_ ? StumpS : StumpN};
        Athlete& catcher = P(throwToKeeper_ ? Keeper : Bowler);
        if (Flat(ball_.pos, end) < 1.1f || Flat(ball_.pos, catcher.pos) < 0.9f || liveTime_ > 14.0f) StumpsHit(throwToKeeper_);
        else if (Vector3Length(ball_.vel) < 0.6f) catcher.GoTo(ball_.pos, 6, dt);
        return;
    }

    // Go and get it.
    if (chaser_ < 0) SecondsToField(&chaser_);
    Athlete& f = P(chaser_);
    const bool idle = human && Vector3Length(Steer(in)) < 0.1f && liveTime_ > 2.5f;   // the computer helps if you stand still
    if (human && !idle) {
        f.Run(Vector3Scale(Steer(in), in.sprint ? 7.6f : 6.0f), dt, 24.0f);
    } else {
        float when = 0.0f;
        Vector3 to = ball_.Landing(1.2f, &when);
        if (bounced_ || when < 0.05f) to = Vector3Add(ball_.pos, Vector3Scale({ball_.vel.x, 0, ball_.vel.z}, std::min(0.9f, Flat(f.pos, ball_.pos) / 8.0f)));
        f.GoTo(to, 6.2f, dt);
    }
    const float flat = Flat(f.pos, ball_.pos);
    const float reach = human ? 1.35f : 1.0f;
    if (flat > reach || ball_.pos.y > 2.5f) return;
    if (!bounced_) {   // in the air: a catch
        if (human && catchWindow_ <= 0.0f) return;   // you have to press for it
        const float hard = Clamp(Vector3Length(ball_.vel) / 40.0f, 0.0f, 0.5f);
        if (human || Rand(0, 1) < 0.74f - hard) {
            f.Play(Athlete::Anim::Catch, 0.6f);
            holder_ = chaser_;
            holdTime_ = 0.0f;
            ++catches_;
            if (mode_ == Mode::Fielding) {
                Shout("CAUGHT!", 1.3f);
                Cheer(0.8f);
                EndBall("");
            } else {
                Out("CAUGHT!");
            }
            return;
        }
        Shout("Dropped!", 1.1f);
        ball_.vel = {ball_.vel.x * 0.15f, 1.0f, ball_.vel.z * 0.15f};
        bounced_ = true;
        return;
    }
    if (ball_.pos.y > 1.6f) return;
    holder_ = chaser_;   // picked up cleanly
    holdTime_ = 0.0f;
    throwToKeeper_ = true;
    if (mode_ == Mode::Fielding && !human) holdTime_ = 0.0f;
    Sound(Sfx::Pickup, ball_.pos, 0.6f);
}

void Cricket::Live(float dt, const SportInput& in)
{
    liveTime_ += dt;
    if (holder_ < 0) {
        if (ball_.Step(dt)) {
            if (!bounced_) bounced_ = true;
            Sound(Sfx::BallBounce, ball_.pos, 0.4f, 1.3f);
        }
        const float x = ball_.pos.x / RopeX, z = ball_.pos.z / RopeZ;
        if (x * x + z * z > 1.0f) {
            Boundary(bounced_ ? 4 : 6);
            return;
        }
    }
    Running(dt, in);
    if (phase_ == Phase::Live) FieldBall(dt, in);
    // Nothing more is going to happen.
    if (phase_ == Phase::Live && liveTime_ > 16.0f && !running_) EndBall("");
}

void Cricket::Boundary(int runs)
{
    Innings& in = innings_[batting_];
    if (mode_ == Mode::Fielding) {
        Shout("Over the rope!", 1.2f);
        EndBall("");
        return;
    }
    if (runs_ % 2 == 1) strikerEnd_ = !strikerEnd_;   // a boundary counts instead of the runs they ran
    runs_ = runs;
    running_ = false;
    (runs == 4 ? in.fours : in.sixes)++;
    Cheer(1.0f);
    const bool yours = YouBat();
    P(strikerEnd_ ? Striker : NonStriker).Play(Athlete::Anim::Cheer, 1.6f);
    P(strikerEnd_ ? NonStriker : Striker).Play(Athlete::Anim::Cheer, 1.6f);
    const bool side = strikerEnd_;
    EndBall(runs == 6 ? "SIX!" : yours ? "FOUR!" : "Four runs.");
    strikerEnd_ = side;
}

void Cricket::Out(const std::string& how)
{
    if (noBall_ && how != "RUN OUT!") {   // you can't be out like that off a no-ball
        EndBall("No ball! Not out");
        return;
    }
    isOut_ = true;
    running_ = false;
    lastWicket_ = how;
    ++innings_[batting_].wickets;
    Cheer(YouBat() ? 0.4f : 1.0f);
    Sound(Sfx::Thud, ball_.pos, 0.7f);
    for (int i = 0; i < Fielders; ++i) P(i).Play(Athlete::Anim::Cheer, 1.8f);
    P(strikerEnd_ ? Striker : NonStriker).Play(Athlete::Anim::Sad, 1.8f);
    EndBall(how);
}

void Cricket::EndBall(const std::string& text)
{
    if (phase_ == Phase::Dead) return;
    phase_ = Phase::Dead;
    phaseTime_ = 0.0f;
    running_ = false;
    Innings& in = innings_[batting_];
    in.runs += runs_;
    if (wide_ || noBall_) {
        ++in.runs;
        ++in.extras;
    } else if (mode_ != Mode::Fielding) {
        ++in.balls;
    }
    counted_ = !(wide_ || noBall_);
    ballText_ = text;
    std::string say = text;
    if (say.empty() && mode_ != Mode::Fielding) say = wide_ ? "Wide" : runs_ == 0 ? "No run" : runs_ == 1 ? "1 run" : std::to_string(runs_) + " runs";
    if (noBall_ && text.empty()) say = "No ball!  " + say;
    if (!say.empty()) Shout(say, 1.7f);
}

void Cricket::AfterBall()
{
    if (mode_ == Mode::Fielding) {
        if (++practiceBall_ >= kFieldingBalls) Finish("Fielding practice: " + std::to_string(catches_) + " catches and " + std::to_string(returned_) + " returns from " + std::to_string(kFieldingBalls) + " balls.");
        else NextBall();
        return;
    }
    Innings& in = innings_[batting_];
    if (counted_ && in.balls % 6 == 0) strikerEnd_ = !strikerEnd_;     // the over is done: change ends
    if (mode_ != Mode::Match) {
        if (in.balls >= kPracticeBalls) {
            Finish(mode_ == Mode::Batting ? "Batting practice: " + std::to_string(in.runs) + " runs, " + std::to_string(in.fours) + " fours, " + std::to_string(in.sixes) + " sixes, out " + std::to_string(in.wickets) + " times."
                                          : "Bowling practice: " + std::to_string(in.wickets) + " wickets for " + std::to_string(in.runs) + " runs in two overs.");
            return;
        }
        NextBall();
        return;
    }
    const bool chased = inningsNo_ == 1 && in.runs > innings_[1 - batting_].runs;
    if (in.balls < Overs * 6 && in.wickets < Wickets && !chased) {
        NextBall();
        return;
    }
    if (inningsNo_ == 0) {
        phase_ = Phase::Break;
        phaseTime_ = 0.0f;
        Shout((YouBat() ? "They need " : "You need ") + std::to_string(in.runs + 1) + " to win", 3.2f);
        return;
    }
    const int you = innings_[0].runs, them = innings_[1].runs;
    const std::string line = std::to_string(you) + "/" + std::to_string(innings_[0].wickets) + " against " + std::to_string(them) + "/" + std::to_string(innings_[1].wickets);
    Cheer(1.0f);
    if (you == them) Finish("The match is tied! " + line + ".");
    else if (you > them) Finish("You win" + (YouBat() ? " by " + std::to_string(Wickets - innings_[0].wickets) + " wickets! " : " by " + std::to_string(you - them) + " runs! ") + line + ".");
    else Finish("You lose" + (YouBat() ? " by " + std::to_string(them - you) + " runs. " : " by " + std::to_string(Wickets - innings_[1].wickets) + " wickets. ") + line + ".");
}

// ------------------------------------------------------------- every frame
void Cricket::Update(float dt, const SportInput& in)
{
    phaseTime_ += dt;
    if (Over()) {
        Common(dt);
        return;
    }
    const bool youBat = YouBat() && !auto_, youBowl = !YouBat() && !auto_;
    Athlete& bowler = P(Bowler);
    switch (phase_) {
    case Phase::Ready:
        for (auto& a : players_) a->Stop(dt);
        ball_.pos = bowler.HandPosition();
        if (youBowl) {
            if (in.choice >= 0 && in.choice < 4) style_ = static_cast<Style>(in.choice);
            // The camera looks down the pitch from behind the bowler: right on screen is -X.
            aim_.x = Clamp(aim_.x - in.look.x * 0.004f - in.move.x * 1.2f * dt, -1.3f, 1.3f);
            aim_.y = Clamp(aim_.y - in.look.y * 0.02f + in.move.y * 4.0f * dt, -3.5f, 5.2f);
            if (in.fire) {
                charging_ = true;
                power_ = std::min(1.0f, power_ + dt / 1.1f);
            } else if (charging_) {
                noBall_ = power_ > 0.94f;   // overstepped
                if (noBall_) Shout("You overstep: NO BALL", 1.2f);
                phase_ = Phase::RunUp;
                phaseTime_ = 0.0f;
            }
        } else if (phaseTime_ > 1.5f) {
            phase_ = Phase::RunUp;
            phaseTime_ = 0.0f;
        }
        break;
    case Phase::RunUp:
        bowler.Run({0, 0, 6.6f}, dt);
        ball_.pos = bowler.HandPosition();
        if (bowler.pos.z > BowlZ - 0.4f || phaseTime_ > 3.0f) Release();
        break;
    case Phase::Flight: {
        flight_ += dt;
        bowler.Stop(dt);
        if (youBat && (in.fire || in.action)) {
            const Shot s = in.move.y < 0 ? Shot::Block : in.move.x < 0 ? Shot::Leg : in.move.x > 0 ? Shot::Off : Shot::Straight;
            Swing(s, in.sprint);
        }
        Athlete& bat = P(strikerEnd_ ? Striker : NonStriker);
        if (!youBat && shot_ != Shot::None && !swung_ && flight_ > swingAt_ - 0.14f) {
            swung_ = true;
            bat.Play(shot_ == Shot::Block ? Athlete::Anim::Block : Athlete::Anim::Swing, 0.5f);
        }
        // Shuffle into line.
        bat.pos.x += Clamp(Clamp(line_, -0.5f, 0.5f) - 0.5f - bat.pos.x, -1.2f * dt, 1.2f * dt);
        // The pitch: bounce towards the stumps as planned.
        ball_.vel.y -= 9.81f * dt;
        ball_.vel = Vector3Add(ball_.vel, Vector3Scale(ball_.curve, dt));
        ball_.pos = Vector3Add(ball_.pos, Vector3Scale(ball_.vel, dt));
        ball_.turn += 900.0f * dt;
        if (!pitched_ && (ball_.pos.z >= aim_.y || ball_.pos.y <= ball_.radius)) {
            pitched_ = true;
            ball_.pos.y = ball_.radius;
            ball_.curve = {0, 0, 0};
            const float v = speed_ * 0.86f, t = (StumpS - ball_.pos.z) / v;
            ball_.vel = {(line_ - ball_.pos.x) / t, (stumpHeight_ - ball_.pos.y + 0.5f * 9.81f * t * t) / t, v};
            Sound(Sfx::BallBounce, ball_.pos, 0.6f, 1.4f);
        }
        // Give a late swing the chance to connect before deciding.
        if (!judged_ && flight_ >= arrive_ && (flight_ >= swingAt_ || !swung_ || shot_ == Shot::None)) {
            if (swung_ || flight_ > arrive_ + 0.15f || !youBat) ReachedBat();
            if (phase_ == Phase::Live) break;
        }
        if (ball_.pos.z >= StumpS && ball_.pos.z - ball_.vel.z * dt < StumpS && std::fabs(ball_.pos.x) < 0.22f && ball_.pos.y < 0.8f) {
            judged_ = true;
            Out("BOWLED!");
            break;
        }
        if (ball_.pos.z >= 9.4f) {   // through to the keeper
            if (std::fabs(line_) > 0.95f && !noBall_) wide_ = true;
            holder_ = Keeper;
            ball_.vel = {0, 0, 0};
            P(Keeper).Play(Athlete::Anim::Catch, 0.6f);
            Sound(Sfx::Thud, ball_.pos, 0.4f, 1.4f);
            EndBall(wide_ ? "Wide!" : swung_ ? "Played and missed" : "");
        }
        break;
    }
    case Phase::Live: Live(dt, in); break;
    case Phase::Dead:
        for (auto& a : players_) a->Stop(dt);
        if (holder_ >= 0) ball_.pos = Vector3Add(P(holder_).pos, {0, 1.15f, 0});
        else ball_.Step(dt);
        if (phaseTime_ > (ballText_.empty() ? 1.2f : 2.1f)) AfterBall();
        break;
    case Phase::Break:
        for (auto& a : players_) a->Stop(dt);
        if (phaseTime_ > 3.4f) {
            inningsNo_ = 1;
            batting_ = 1 - batting_;
            Teams();
            NextBall();
        }
        break;
    }
    Common(dt);
}

// ------------------------------------------------------------------- drawing
void Cricket::Draw(Renderer& r) const
{
    for (const auto& a : players_) a->Draw(r);
    const bool far = Vector3Distance(r.ViewCentre(), ball_.pos) > 18.0f;   // keep it visible from far away
    const float k = ball_.radius * (far ? 1.9f : 1.15f);
    r.Draw(Shape::Sphere, xf::Compose(ball_.pos, {k, k, k}), {196, 30, 36, 255}, Surface{nullptr, {1, 1}, 0.35f, 1.0f});
    if (phase_ == Phase::Live && !YouBat() && chaser_ >= 0) {
        const Vector3 p = P(chaser_).pos;
        Arrow(r, {p.x, p.y + 2.05f, p.z}, {120, 255, 150, 255});
    }
    if (phase_ == Phase::Live && holder_ < 0 && !thrown_) {
        const Vector3 land = bounced_ ? ball_.pos : ball_.Landing(0.06f);
        Ring(r, {land.x, 0, land.z}, 0.7f, bounced_ ? Color{255, 255, 255, 255} : Color{255, 170, 90, 255});
    }
    if (!auto_ && !YouBat() && (phase_ == Phase::Ready || phase_ == Phase::RunUp)) Ring(r, {aim_.x, 0, aim_.y}, 0.28f, {255, 220, 90, 255});
    if (YouBat() && phase_ == Phase::Flight && !pitched_) Ring(r, {aim_.x, 0, aim_.y}, 0.2f, {255, 120, 90, 255});   // where it will pitch
}

SportView Cricket::View() const
{
    if (phase_ == Phase::Live || (phase_ == Phase::Dead && hitBall_)) {
        if (!YouBat() && chaser_ >= 0 && phase_ == Phase::Live) return {P(chaser_).pos, 9.5f, 2.6f, true, 0, 0};   // you run after it
        const float yaw = std::atan2(ball_.pos.x, -(ball_.pos.z - StrikeZ));   // follow the shot
        return {Vector3Lerp({0, 0, StrikeZ}, {ball_.pos.x, 0, ball_.pos.z}, 0.35f), 12.0f, 3.0f, false, yaw, -0.3f};
    }
    if (YouBat()) return {{-0.1f, 0, StrikeZ + 0.5f}, 4.4f, 2.0f, false, 0.0f, -0.16f};
    return {{0, 0, std::min(P(Bowler).pos.z, -11.0f) + 1.0f}, 5.2f, 2.4f, false, PI, -0.15f};
}

SportHud Cricket::Hud() const
{
    SportHud h;
    const Innings& in = innings_[batting_];
    const char* names[4] = {"CRICKET: TWO OVERS A SIDE", "BATTING PRACTICE", "BOWLING PRACTICE", "FIELDING PRACTICE"};
    h.title = names[static_cast<int>(mode_)];
    if (mode_ == Mode::Fielding) {
        h.score = "Catches  " + std::to_string(catches_);
        h.detail = "Ball " + std::to_string(std::min(practiceBall_ + 1, kFieldingBalls)) + " of " + std::to_string(kFieldingBalls);
    } else {
        h.score = std::string(YouBat() ? "You  " : "Computing  ") + std::to_string(in.runs) + "/" + std::to_string(in.wickets) + "   (" + OversText(in) + " overs)";
        if (mode_ == Mode::Match && inningsNo_ == 1) {
            const int need = innings_[1 - batting_].runs + 1 - in.runs;
            h.detail = need > 0 ? "Need " + std::to_string(need) + " from " + std::to_string(Overs * 6 - in.balls) + " balls" : "";
        }
    }
    h.message = message_;
    if (phase_ == Phase::Live && !YouBat()) {
        h.hint = holder_ == chaser_ && holder_ >= 0 ? "Left click: throw to the keeper     E: throw to the bowler's end"
                                                    : bounced_ ? "Run to the ball to pick it up     Shift: sprint" : "Get under it!  E or left click to catch";
    } else if (phase_ == Phase::Live) {
        h.hint = running_ ? "Running..." : "E: run!" + (runs_ ? "     (" + std::to_string(runs_) + " so far)" : std::string());
    } else if (YouBat()) {
        h.hint = "Left click as the ball reaches you     A: leg side   D: off side   S: block     Shift: hit it in the air";
    } else {
        h.hint = std::string("Mouse: aim     1 Fast  2 Swing  3 Off spin  4 Leg spin  (") + kStyles[static_cast<int>(style_)] + ")     Hold left click: speed, let go to bowl";
        if (charging_ && phase_ == Phase::Ready) {
            h.meter = power_;
            h.sweetFrom = 0.6f;
            h.sweetTo = 0.92f;
        }
    }
    return h;
}
