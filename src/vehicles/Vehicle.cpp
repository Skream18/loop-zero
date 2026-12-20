#include "vehicles/Vehicle.h"

#include "core/Transform.h"
#include "raymath.h"
#include "roam/Throwables.h"

#include <algorithm>
#include <cmath>

namespace {

//                         name              halfL  halfW  h     bodyTop cabin          base  wheel  max   rev  acc  brake steer weight seat                     eye    panes cam
const VehicleSpec kBus{"bus",            5.5f, 1.25f, 3.2f, 1.72f, -5.45f, 5.45f, 6.7f, 0.52f, 17.0f, 5.0f, 2.6f, 7.5f, 36.0f, 4.0f, {4.35f, 0.62f, -0.6f},  1.22f, 6, 13.5f};
const VehicleSpec kSedan{"sedan",        2.2f, 0.88f, 1.42f, 0.86f, -1.35f, 1.0f,  2.75f, 0.33f, 30.0f, 8.0f, 6.0f, 12.0f, 34.0f, 1.1f, {0.25f, 0.0f, -0.38f}, 1.13f, 2, 6.2f};
const VehicleSpec kHatch{"hatchback",    1.85f, 0.82f, 1.48f, 0.86f, -1.75f, 0.85f, 2.3f, 0.30f, 25.0f, 7.0f, 7.2f, 12.5f, 40.0f, 0.9f, {0.15f, 0.0f, -0.36f}, 1.15f, 2, 5.6f};
const VehicleSpec kPickup{"pickup truck", 2.6f, 0.95f, 1.8f, 1.08f, -0.25f, 1.45f, 3.3f, 0.40f, 24.0f, 7.0f, 4.6f, 10.0f, 32.0f, 1.7f, {0.55f, 0.2f, -0.4f},  1.2f, 1, 7.0f};

const Color kGlass{66, 92, 104, 84};
const Color kTyre{25, 25, 28, 255};

Matrix At(const Matrix& frame, Vector3 c, Vector3 size, Vector3 rot = {0, 0, 0})
{
    return MatrixMultiply(xf::Compose(c, size, rot), frame);
}

Color Shade(Color c, float k)
{
    auto f = [k](unsigned char v) { return static_cast<unsigned char>(Clamp(v * k, 0.0f, 255.0f)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}

// A rectangle on the ground, for collisions.
struct Rect2 {
    Vector2 c, ax, az;   // centre, unit axes
    float hx, hz;
};

Rect2 RectOf(Vector3 pos, float yaw, float hx, float hz)
{
    const float a = yaw * DEG2RAD;
    return {{pos.x, pos.z}, {std::cos(a), -std::sin(a)}, {std::sin(a), std::cos(a)}, hx, hz};
}

float Dot(Vector2 a, Vector2 b) { return a.x * b.x + a.y * b.y; }

// Separating-axis test. Returns the shortest way to push a out of b.
bool Overlap(const Rect2& a, const Rect2& b, Vector2& normal, float& depth)
{
    const Vector2 axes[4] = {a.ax, a.az, b.ax, b.az};
    const Vector2 d{a.c.x - b.c.x, a.c.y - b.c.y};
    depth = 1e9f;
    for (const Vector2& n : axes) {
        const float ra = a.hx * std::fabs(Dot(a.ax, n)) + a.hz * std::fabs(Dot(a.az, n));
        const float rb = b.hx * std::fabs(Dot(b.ax, n)) + b.hz * std::fabs(Dot(b.az, n));
        const float dist = Dot(d, n), o = ra + rb - std::fabs(dist);
        if (o <= 0.0f) return false;
        if (o < depth) {
            depth = o;
            normal = dist < 0 ? Vector2{-n.x, -n.y} : n;
        }
    }
    return true;
}

} // namespace

// ================================================================== basics
Vehicle::Vehicle(const VehicleSpec& spec, Vector3 pos, float yawDeg, Color color)
    : spec_(spec), pos_(pos), yaw_(yawDeg), color_(color)
{
    BuildPanes();
}

std::unique_ptr<Vehicle> Vehicle::Make(const VehicleSpot& s)
{
    switch (s.kind) {
    case VehicleKind::Bus: return std::make_unique<Bus>(s.pos, s.yawDeg, s.color, false);
    case VehicleKind::YellowBus: return std::make_unique<Bus>(s.pos, s.yawDeg, s.color, true);
    case VehicleKind::Hatchback: return std::make_unique<Hatchback>(s.pos, s.yawDeg, s.color);
    case VehicleKind::Pickup: return std::make_unique<PickupTruck>(s.pos, s.yawDeg, s.color);
    default: return std::make_unique<Sedan>(s.pos, s.yawDeg, s.color);
    }
}

void Vehicle::BuildPanes()
{
    panes_.clear();
    const VehicleSpec& s = spec_;
    const float y0 = s.bodyTop + 0.04f, y1 = s.height - 0.14f, h = y1 - y0, y = (y0 + y1) / 2;
    const float w = s.halfWidth * 2 - 0.22f;
    panes_.push_back({Pane::Intact, Pane::Front, {s.cabinFront, y, 0}, {0.03f, h, w}});
    panes_.push_back({Pane::Intact, Pane::Back, {s.cabinBack, y, 0}, {0.03f, h, w}});
    const float length = s.cabinFront - s.cabinBack, step = length / s.sidePanes;
    for (int i = 0; i < s.sidePanes; ++i) {
        const float x = s.cabinBack + (i + 0.5f) * step;
        panes_.push_back({Pane::Intact, Pane::Left, {x, y, -s.halfWidth}, {step - 0.14f, h, 0.03f}});
        panes_.push_back({Pane::Intact, Pane::Right, {x, y, s.halfWidth}, {step - 0.14f, h, 0.03f}});
    }
}

Matrix Vehicle::Frame() const { return xf::Pose(pos_, yaw_); }

Vector3 Vehicle::Forward() const { return {std::cos(yaw_ * DEG2RAD), 0, -std::sin(yaw_ * DEG2RAD)}; }

Vector3 Vehicle::ToWorld(Vector3 p) const { return Vector3Transform(p, Frame()); }

Vector3 Vehicle::ToLocal(Vector3 p) const
{
    return Vector3Transform(Vector3Subtract(p, pos_), MatrixRotateY(-yaw_ * DEG2RAD));
}

float Vehicle::DistanceTo(Vector3 p) const
{
    const Vector3 l = ToLocal(p);
    const float dx = std::max(0.0f, std::fabs(l.x) - spec_.halfLength), dz = std::max(0.0f, std::fabs(l.z) - spec_.halfWidth);
    return std::sqrt(dx * dx + dz * dz);
}

bool Vehicle::Covers(Vector3 p, float m) const
{
    const Vector3 l = ToLocal(p);
    return std::fabs(l.x) < spec_.halfLength + m && std::fabs(l.z) < spec_.halfWidth + m;
}

Vector3 Vehicle::ExitSpot(int side) const
{
    const float out = spec_.halfWidth + 0.75f;
    Vector3 p;
    switch (side) {
    case 0: p = ToWorld({spec_.seat.x, 0, -out}); break;
    case 1: p = ToWorld({spec_.seat.x, 0, out}); break;
    case 2: p = ToWorld({-spec_.halfLength - 0.8f, 0, 0}); break;
    default: p = ToWorld({spec_.halfLength + 0.8f, 0, 0}); break;
    }
    p.y = pos_.y;
    return p;
}

void Vehicle::Park(Vector3 pos, float yawDeg)
{
    pos_ = pos;
    yaw_ = yawDeg;
    speed_ = steer_ = 0.0f;
    push_ = {0, 0, 0};
}

// People, cameras and bullets of stone use boxes that line up with the world,
// so a turned vehicle is covered by a row of small ones.
void Vehicle::CollectColliders(std::vector<BoundingBox>& out) const
{
    auto add = [&](float x0, float x1, float top) {
        const float a = yaw_ * DEG2RAD, c = std::fabs(std::cos(a)), s = std::fabs(std::sin(a));
        const bool straight = c < 0.02f || s < 0.02f;
        const int n = straight ? 1 : std::max(1, static_cast<int>(std::ceil((x1 - x0) / (spec_.halfWidth * 1.1f))));
        const float hx = (x1 - x0) / n / 2, hz = spec_.halfWidth;
        const float ex = straight ? hx * c + hz * s : hz * 0.95f, ez = straight ? hx * s + hz * c : hz * 0.95f;
        for (int i = 0; i < n; ++i) {
            const Vector3 m = ToWorld({x0 + (i + 0.5f) * (x1 - x0) / n, 0, 0});
            out.push_back({{m.x - ex, pos_.y, m.z - ez}, {m.x + ex, pos_.y + top, m.z + ez}});
        }
    };
    add(-spec_.halfLength, spec_.halfLength, spec_.bodyTop);
    add(spec_.cabinBack, spec_.cabinFront, spec_.height);
}

// ================================================================= driving
float Vehicle::SpeedKmh() const { return std::fabs(speed_) * 3.6f; }
float Vehicle::TopSpeed() const { return spec_.maxSpeed * (1.0f - 0.55f * Damage()); }

bool Vehicle::Moving() const { return std::fabs(speed_) > 0.05f || Vector3Length(push_) > 0.05f; }

void Vehicle::Step(float dt, const DriveInput& in, const std::vector<BoundingBox>& solid, const BoundingBox& bounds,
                   const std::vector<std::unique_ptr<Vehicle>>& all, std::vector<VehicleEvent>& events)
{
    const VehicleSpec& s = spec_;
    throttle_ = in.throttle;
    const float before = speed_;

    // Engine, brakes and rolling resistance.
    braking_ = in.handbrake || (in.throttle < 0 && speed_ > 0.4f) || (in.throttle > 0 && speed_ < -0.4f);
    auto slow = [&](float amount) { speed_ = speed_ > 0 ? std::max(0.0f, speed_ - amount * dt) : std::min(0.0f, speed_ + amount * dt); };
    if (in.handbrake) slow(s.braking * 1.1f);
    else if (braking_) slow(s.braking * std::fabs(in.throttle));
    else if (in.throttle > 0) speed_ += s.acceleration * in.throttle * std::max(0.0f, 1.0f - speed_ / TopSpeed()) * 1.3f * dt;
    else if (in.throttle < 0) speed_ = std::max(-s.reverseSpeed, speed_ + s.acceleration * 0.7f * in.throttle * dt);
    if (in.throttle == 0.0f) slow(0.9f + 0.03f * std::fabs(speed_));
    if (speed_ > TopSpeed()) slow(4.0f);
    skidding_ = in.handbrake && std::fabs(speed_) > 4.0f;

    // Steering: gentler at speed, and the wheels need a moment to turn.
    const float limit = s.maxSteer * Lerp(1.0f, 0.22f, Clamp(std::fabs(speed_) / s.maxSpeed * 1.2f, 0.0f, 1.0f));
    const float want = in.steer * limit, rate = 95.0f * dt;
    steer_ += Clamp(want - steer_, -rate, rate);
    const float turn = speed_ / s.wheelBase * std::tan(steer_ * DEG2RAD) * (skidding_ ? 1.5f : 1.0f);

    // Move in small steps so nothing is skipped at speed.
    const int steps = std::max(1, static_cast<int>(std::ceil((std::fabs(speed_) + Vector3Length(push_)) * dt / 0.15f)));
    const float h = dt / steps;
    for (int i = 0; i < steps; ++i) {
        yaw_ -= speed_ / s.wheelBase * std::tan(steer_ * DEG2RAD) * (skidding_ ? 1.5f : 1.0f) * h * RAD2DEG;
        pos_ = Vector3Add(pos_, Vector3Scale(Vector3Add(Vector3Scale(Forward(), speed_), push_), h));

        auto velocityInto = [&](Vector2 n) {
            const Vector3 v = Vector3Add(Vector3Scale(Forward(), speed_), push_);
            return -(v.x * n.x + v.z * n.y);
        };
        auto shove = [&](Vector2 n, float depth) { pos_.x += n.x * depth; pos_.z += n.y * depth; };
        auto contact = [&](Vector2 n) {
            return Vector3{pos_.x - n.x * (std::fabs(Dot({Forward().x, Forward().z}, n)) > 0.7f ? s.halfLength : s.halfWidth), pos_.y + 0.8f,
                           pos_.z - n.y * (std::fabs(Dot({Forward().x, Forward().z}, n)) > 0.7f ? s.halfLength : s.halfWidth)};
        };

        for (const BoundingBox& b : solid) {
            if (b.max.y < pos_.y + 0.35f || b.min.y > pos_.y + s.height) continue;
            const Rect2 me = RectOf(pos_, yaw_, s.halfLength, s.halfWidth);
            const Rect2 box{{(b.min.x + b.max.x) / 2, (b.min.z + b.max.z) / 2}, {1, 0}, {0, 1}, (b.max.x - b.min.x) / 2, (b.max.z - b.min.z) / 2};
            Vector2 n;
            float depth;
            if (!Overlap(me, box, n, depth)) continue;
            shove(n, depth);
            if (const float v = velocityInto(n); v > 0) Hit({n.x, 0, n.y}, v, contact(n), events);
        }
        for (const auto& o : all) {
            if (o.get() == this) continue;
            Vector2 n;
            float depth;
            if (!Overlap(RectOf(pos_, yaw_, s.halfLength, s.halfWidth),
                         RectOf(o->pos_, o->yaw_, o->spec_.halfLength, o->spec_.halfWidth), n, depth)) continue;
            shove(n, depth);
            const float v = velocityInto(n);
            if (v <= 0) continue;
            // The other one is shoved away: heavy vehicles push light ones far.
            const float share = s.weight / (s.weight + o->spec_.weight);
            o->push_ = Vector3Add(o->push_, {-n.x * v * share, 0, -n.y * v * share});
            o->Hit({-n.x, 0, -n.y}, v * share * 1.2f, contact(n), events);
            Hit({n.x, 0, n.y}, v * (1.0f - share * 0.5f), contact(n), events);
        }
        // The edge of the area.
        const Rect2 me = RectOf(pos_, yaw_, s.halfLength, s.halfWidth);
        const float ex = me.hx * std::fabs(me.ax.x) + me.hz * std::fabs(me.az.x), ez = me.hx * std::fabs(me.ax.y) + me.hz * std::fabs(me.az.y);
        const struct { float over; Vector2 n; } edges[4] = {{bounds.min.x + ex - pos_.x, {1, 0}}, {pos_.x - bounds.max.x + ex, {-1, 0}},
                                                            {bounds.min.z + ez - pos_.z, {0, 1}}, {pos_.z - bounds.max.z + ez, {0, -1}}};
        for (const auto& e : edges) {
            if (e.over <= 0) continue;
            shove(e.n, e.over);
            if (const float v = velocityInto(e.n); v > 0) Hit({e.n.x, 0, e.n.y}, v, contact(e.n), events);
        }
    }
    const float slide = Vector3Length(push_);
    push_ = slide > 0.05f ? Vector3Scale(push_, std::max(0.0f, slide - 6.0f * dt) / slide) : Vector3{0, 0, 0};
    wheelSpin_ += speed_ * dt / s.wheelRadius * RAD2DEG;

    // The body leans in corners and dips when braking.
    const float force = Clamp((speed_ - before) / std::max(dt, 1e-4f), -15.0f, 15.0f);
    pitchVel_ += (force * 1.6f - pitchBody_ * 60.0f - pitchVel_ * 8.0f) * dt;
    rollVel_ += (turn * speed_ * 3.0f - rollBody_ * 60.0f - rollVel_ * 7.0f) * dt;
    pitchBody_ = Clamp(pitchBody_ + pitchVel_ * dt, -4.0f, 4.0f);
    rollBody_ = Clamp(rollBody_ + rollVel_ * dt, -6.0f, 6.0f);
}

// ================================================================== damage
Pane::Side Vehicle::SideOf(Vector3 n) const
{
    if (std::fabs(n.x) > std::fabs(n.z)) return n.x > 0 ? Pane::Front : Pane::Back;
    return n.z > 0 ? Pane::Right : Pane::Left;
}

// normal points away from what we hit.
void Vehicle::Hit(Vector3 normal, float impact, Vector3 at, std::vector<VehicleEvent>& events)
{
    const Vector3 f = Forward();
    const float along = f.x * normal.x + f.z * normal.z;
    if (std::fabs(along) > 0.5f) {
        if (speed_ * along < 0) speed_ = std::fabs(speed_) < 1.0f ? 0.0f : -speed_ * 0.18f;   // head-on
    } else {
        speed_ *= 1.0f - 0.25f * std::fabs(along);   // scraping along a wall
    }
    const float into = -(push_.x * normal.x + push_.z * normal.z);
    if (into > 0) push_ = Vector3Add(push_, Vector3Scale(normal, into * 1.2f));
    if (impact < 1.2f) return;

    events.push_back({VehicleEvent::Crash, at, normal, impact});
    const Vector3 hitDir = Vector3Transform(Vector3Negate(normal), MatrixRotateY(-yaw_ * DEG2RAD));
    const Pane::Side side = SideOf(hitDir);
    damage_[side] = std::min(1.0f, damage_[side] + std::max(0.0f, impact - 2.0f) * 0.07f);
    rollVel_ += hitDir.z * impact * 6.0f;
    pitchVel_ -= hitDir.x * impact * 6.0f;
    if (impact > 6.0f) BreakSide(side, impact > 11.0f ? 3 : 1, events);
}

void Vehicle::BreakSide(Pane::Side side, int count, std::vector<VehicleEvent>& events)
{
    for (Pane& p : panes_) {
        if (p.side != side || p.state == Pane::Broken || count <= 0) continue;
        p.state = Pane::Broken;
        --count;
        const float d = side == Pane::Front || side == Pane::Right ? 1.0f : -1.0f;
        const Vector3 n = side == Pane::Front || side == Pane::Back ? Vector3{d, 0, 0} : Vector3{0, 0, d};
        events.push_back({VehicleEvent::Shatter, ToWorld(p.centre), Vector3Transform(n, MatrixRotateY(yaw_ * DEG2RAD)), 8.0f});
    }
}

float Vehicle::Damage() const
{
    return Clamp((damage_[0] + damage_[1] + damage_[2] + damage_[3]) * 0.5f, 0.0f, 1.0f);
}

int Vehicle::BrokenPanes() const
{
    return static_cast<int>(std::count_if(panes_.begin(), panes_.end(), [](const Pane& p) { return p.state == Pane::Broken; }));
}

bool Vehicle::NeedsRepair() const
{
    return Damage() > 0.0f || std::any_of(panes_.begin(), panes_.end(), [](const Pane& p) { return p.state != Pane::Intact; });
}

void Vehicle::Repair()
{
    for (float& d : damage_) d = 0.0f;
    for (Pane& p : panes_) p.state = Pane::Intact;
}

void Vehicle::HitBy(Throwable& t, std::vector<Impact>& impacts, std::vector<VehicleEvent>& events)
{
    Vector3 p = ToLocal(t.pos);
    const float r = t.radius;
    const struct { float x0, x1, y0, y1; } parts[2] = {{-spec_.halfLength, spec_.halfLength, 0.25f, spec_.bodyTop},
                                                       {spec_.cabinBack, spec_.cabinFront, spec_.bodyTop, spec_.height}};
    for (const auto& b : parts) {
        const Vector3 c{Clamp(p.x, b.x0, b.x1), Clamp(p.y, b.y0, b.y1), Clamp(p.z, -spec_.halfWidth, spec_.halfWidth)};
        Vector3 n = Vector3Subtract(p, c);
        const float d = Vector3Length(n);
        if (d >= r) continue;
        if (d > 1e-5f) {
            n = Vector3Scale(n, 1.0f / d);
            p = Vector3Add(c, Vector3Scale(n, r));
        } else {   // inside: leave through the nearest side
            const float depth[5] = {p.x - b.x0, b.x1 - p.x, p.z + spec_.halfWidth, spec_.halfWidth - p.z, b.y1 - p.y};
            const Vector3 ns[5] = {{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}};
            const int i = static_cast<int>(std::min_element(depth, depth + 5) - depth);
            n = ns[i];
            p = Vector3Add(p, Vector3Scale(n, depth[i] + r));
        }
        const Vector3 wn = Vector3Transform(n, MatrixRotateY(yaw_ * DEG2RAD));
        const Vector3 relative = Vector3Subtract(t.vel, Vector3Scale(Forward(), speed_));
        const float into = -Vector3DotProduct(relative, wn);
        t.pos = ToWorld(p);
        if (into <= 0.0f) continue;
        t.vel = Vector3Scale(Vector3Add(t.vel, Vector3Scale(wn, into * (1.0f + t.bounce))), 0.85f);
        if (into > 1.2f) impacts.push_back({Vector3Subtract(t.pos, Vector3Scale(wn, r)), wn, into, t.kind, false});

        // Did it hit a window? Light things only crack it.
        const Pane::Side side = SideOf(n);
        const float force = into * (t.kind == ThrowKind::Stone ? 1.0f : t.kind == ThrowKind::Ball ? 0.55f : 0.45f);
        for (Pane& w : panes_) {
            if (w.side != side || w.state == Pane::Broken || std::fabs(n.y) > 0.6f) continue;
            const bool ends = side == Pane::Front || side == Pane::Back;
            const float u = ends ? p.z - w.centre.z : p.x - w.centre.x, half = (ends ? w.size.z : w.size.x) / 2;
            if (std::fabs(u) > half || std::fabs(p.y - w.centre.y) > w.size.y / 2) continue;
            if (force > 9.0f || (w.state == Pane::Cracked && force > 4.0f)) {
                w.state = Pane::Broken;
                events.push_back({VehicleEvent::Shatter, t.pos, wn, into});
                t.vel = Vector3Scale(t.vel, 0.4f);
            } else if (force > 4.0f) {
                w.state = Pane::Cracked;
                events.push_back({VehicleEvent::Crack, t.pos, wn, into});
            }
        }
    }
}

void Vehicle::AddLights(std::vector<PointLight>& out) const
{
    if (!lightsOn_) return;
    const float strength = 2.6f * (1.0f - 0.7f * damage_[Pane::Front]);
    for (float ahead : {4.5f, 11.0f}) {
        Vector3 p = ToWorld({spec_.halfLength + ahead, 0, 0});
        p.y = 1.3f;
        out.push_back({p, {strength, strength * 0.94f, strength * 0.78f}, ahead + 6.0f});
    }
}

// ================================================================= drawing
void Vehicle::Draw(AreaKit& kit) const
{
    Renderer& r = kit.R();
    const VehicleSpec& s = spec_;
    const Matrix ground = Frame();
    // The body sits on springs: it rolls and pitches a little above the wheels.
    const Matrix f = MatrixMultiply(MatrixMultiply(MatrixRotateZ(pitchBody_ * DEG2RAD), MatrixRotateX(rollBody_ * DEG2RAD)), ground);
    const bool far = Vector3Distance(r.ViewCentre(), pos_) > 48.0f;
    const float L = s.halfLength, W = s.halfWidth, floor = s.wheelRadius * 0.85f;

    // Lower body, roof.
    r.Draw(Shape::Cube, At(f, {0, (floor + s.bodyTop) / 2, 0}, {L * 2, s.bodyTop - floor, W * 2}), color_);
    const float cx = (s.cabinBack + s.cabinFront) / 2, cl = s.cabinFront - s.cabinBack;
    r.Draw(Shape::Cube, At(f, {cx, s.height - 0.06f, 0}, {cl, 0.12f, W * 2 - 0.06f}), color_);
    if (far) {
        r.Draw(Shape::Cube, At(f, {cx, (s.bodyTop + s.height) / 2, 0}, {cl - 0.02f, s.height - s.bodyTop - 0.1f, W * 2 - 0.04f}), {42, 54, 64, 255});
    } else {
        // Pillars between the windows, and seats you can see through them.
        const float ph = s.height - s.bodyTop, py = (s.bodyTop + s.height) / 2 - 0.03f, step = cl / s.sidePanes;
        for (int i = 0; i <= s.sidePanes; ++i)
            for (float z : {-W + 0.035f, W - 0.035f})
                r.Draw(Shape::Cube, At(f, {s.cabinBack + i * step + (i == 0 ? 0.05f : i == s.sidePanes ? -0.05f : 0.0f), py, z}, {0.12f, ph, 0.07f}), color_);
        const Color seat{52, 54, 64, 255};
        for (float z : {-W * 0.45f, W * 0.45f})
            r.Draw(Shape::Cube, At(f, {cx - 0.2f, s.bodyTop + ph * 0.14f, z}, {cl * 0.62f, ph * 0.34f, W * 0.6f}), seat);
        r.Draw(Shape::Cube, At(f, {s.cabinFront - 0.22f, s.bodyTop + 0.03f, 0}, {0.35f, 0.1f, W * 1.8f}), {34, 36, 42, 255});   // dashboard
        if (Vector3Distance(r.ViewCentre(), pos_) < 16.0f) {   // the steering wheel turns with the wheels
            const Matrix column = MatrixMultiply(MatrixMultiply(MatrixRotateX(steer_ * 3.0f * DEG2RAD), MatrixRotateZ(-28 * DEG2RAD)),
                                                 MatrixMultiply(MatrixTranslate(s.seat.x + 0.5f, s.seat.y + s.eyeHeight - 0.34f, s.seat.z), f));
            for (int i = 0; i < 12; ++i) {
                const float a = i * 30.0f;
                r.Draw(Shape::Cube, At(column, {0, std::cos(a * DEG2RAD) * 0.17f, std::sin(a * DEG2RAD) * 0.17f}, {0.03f, 0.028f, 0.1f}, {a, 0, 0}), {26, 26, 30, 255});
            }
            r.Draw(Shape::Cube, At(column, {0, 0, 0}, {0.03f, 0.05f, 0.33f}), {44, 44, 50, 255});
        }
    }

    // Lights at both ends. A smashed corner loses its lamp.
    const bool frontOk = damage_[Pane::Front] < 0.75f, backOk = damage_[Pane::Back] < 0.75f;
    const float ly = (floor + s.bodyTop) / 2 + 0.08f;
    for (float z : {-W * 0.72f, W * 0.72f}) {
        const bool head = lightsOn_ && frontOk;
        r.Draw(Shape::Cube, At(f, {L + 0.01f, ly, z}, {0.04f, 0.15f, W * 0.34f}), frontOk ? Color{250, 246, 226, 255} : Color{70, 70, 70, 255},
               Surface{nullptr, {1, 1}, head ? 1.0f : 0.0f, 3.0f});
        const bool tail = backOk && (braking_ || lightsOn_);
        r.Draw(Shape::Cube, At(f, {-L - 0.01f, ly, z}, {0.04f, 0.15f, W * 0.3f}), backOk ? Color{210, 24, 24, 255} : Color{60, 30, 30, 255},
               Surface{nullptr, {1, 1}, tail ? 1.0f : 0.0f, braking_ ? 2.8f : 0.7f});
        if (speed_ < -0.1f)
            r.Draw(Shape::Cube, At(f, {-L - 0.015f, ly - 0.14f, z * 0.7f}, {0.04f, 0.08f, 0.16f}), WHITE, Surface{nullptr, {1, 1}, 1.0f, 1.6f});
    }
    // Bumpers hang crooked when bent.
    const Color bumper = Shade(color_, 0.72f);
    r.Draw(Shape::Cube, At(f, {L + 0.05f, floor + 0.1f, 0}, {0.14f, 0.2f, W * 1.95f}, {damage_[Pane::Front] * 14.0f, 0, 0}), bumper);
    r.Draw(Shape::Cube, At(f, {-L - 0.05f, floor + 0.1f, 0}, {0.14f, 0.2f, W * 1.95f}, {-damage_[Pane::Back] * 14.0f, 0, 0}), bumper);

    // Dents: scraped metal panels, more and larger with damage.
    if (!far)
        for (int side = 0; side < 4; ++side) {
            const int dents = static_cast<int>(std::ceil(damage_[side] * 5.0f));
            for (int i = 0; i < dents; ++i) {
                const float u = std::sin(i * 2.4f + side) * 0.7f, v = 0.35f + 0.3f * std::sin(i * 3.7f + side * 2.0f);
                const float y = floor + (s.bodyTop - floor) * v, big = 0.18f + 0.12f * i * damage_[side];
                const bool ends = side < 2;
                const float d = side == 0 || side == 3 ? 1.0f : -1.0f;
                const Vector3 c = ends ? Vector3{d * (L + 0.005f), y, u * W} : Vector3{u * L, y, d * (W + 0.005f)};
                const Vector3 size = ends ? Vector3{0.03f, big, big * 1.7f} : Vector3{big * 2.2f, big, 0.03f};
                r.Draw(Shape::Cube, At(f, c, size, {ends ? i * 23.0f : 0.0f, 0, ends ? 0.0f : i * 17.0f}), i % 2 ? Color{96, 92, 88, 255} : Shade(color_, 0.5f));
            }
        }

    // Wheels: they spin, and the front ones steer.
    for (float x : {-s.wheelBase / 2, s.wheelBase / 2})
        for (float z : {-W + 0.1f, W - 0.1f}) {
            Matrix m = MatrixMultiply(xf::Compose({0, -0.13f, 0}, {s.wheelRadius, 0.26f, s.wheelRadius}), MatrixRotateX(90 * DEG2RAD));
            m = MatrixMultiply(m, MatrixRotateZ(-wheelSpin_ * DEG2RAD));
            if (x > 0) m = MatrixMultiply(m, MatrixRotateY(-steer_ * DEG2RAD));
            const Matrix place = MatrixMultiply(MatrixTranslate(x, s.wheelRadius, z), ground);
            r.Draw(Shape::Cylinder, MatrixMultiply(m, place), kTyre);
            if (far) continue;
            Matrix hub = MatrixMultiply(xf::Compose({0, 0, 0}, {s.wheelRadius * 1.15f, s.wheelRadius * 0.22f, 0.28f}), MatrixRotateZ(-wheelSpin_ * DEG2RAD));
            if (x > 0) hub = MatrixMultiply(hub, MatrixRotateY(-steer_ * DEG2RAD));
            r.Draw(Shape::Cube, MatrixMultiply(hub, place), {176, 178, 184, 255});
        }
    if (!far || spec_.weight > 2) DrawDetails(kit, f);
}

void Vehicle::DrawTransparent(AreaKit& kit) const
{
    Renderer& r = kit.R();
    r.Draw(Shape::Quad, xf::Compose({pos_.x, pos_.y + 0.045f, pos_.z}, {spec_.halfLength * 2.25f, spec_.halfWidth * 2.7f, 1}, {-90, yaw_, 0}),
           {0, 0, 0, 140}, Surface{&kit.TB().Blob(), {1, 1}, 1.0f, 0.0f, 1.0f, false});
    if (Vector3Distance(r.ViewCentre(), pos_) > 48.0f) return;
    const Matrix f = MatrixMultiply(MatrixMultiply(MatrixRotateZ(pitchBody_ * DEG2RAD), MatrixRotateX(rollBody_ * DEG2RAD)), Frame());
    for (const Pane& p : panes_) {
        const bool ends = p.side == Pane::Front || p.side == Pane::Back;
        auto bit = [&](float u, float v, float wide, float tall, float angle, Color c) {
            const Vector3 at = ends ? Vector3{p.centre.x, p.centre.y + v * p.size.y, u * p.size.z}
                                    : Vector3{p.centre.x + u * p.size.x, p.centre.y + v * p.size.y, p.centre.z};
            const Vector3 size = ends ? Vector3{0.036f, tall, wide} : Vector3{wide, tall, 0.036f};
            r.Draw(Shape::Cube, At(f, at, size, ends ? Vector3{angle, 0, 0} : Vector3{0, 0, angle}), c);
        };
        if (p.state == Pane::Broken) {   // jagged pieces left in the frame
            for (int i = 0; i < 5; ++i)
                bit(-0.4f + i * 0.2f, i % 2 ? -0.43f : 0.43f, 0.11f, p.size.y * 0.2f, 45.0f + i * 13.0f, {170, 206, 214, 150});
            continue;
        }
        r.Draw(Shape::Cube, At(f, p.centre, p.size), kGlass);
        if (p.state == Pane::Cracked)
            for (int i = 0; i < 6; ++i) bit(0.04f * (i % 3 - 1), 0.04f * (i % 2), p.size.y * 0.8f, 0.012f, i * 30.0f + 8.0f, {236, 244, 248, 220});
    }
}

// ============================================================ the four types
Bus::Bus(Vector3 pos, float yawDeg, Color color, bool yellow) : Vehicle(kBus, pos, yawDeg, color), yellow_(yellow) {}

void Bus::DrawDetails(AreaKit& kit, const Matrix& f) const
{
    Renderer& r = kit.R();
    const float L = kBus.halfLength, W = kBus.halfWidth;
    if (!yellow_) {
        const Texture2D& dest = kit.T().Sign("COMSATS", {200, 210, 216, 255}, {40, 80, 140, 255}, 512, 96);
        const Texture2D& name = kit.T().Sign("COMSATS  Islamabad", {236, 236, 230, 255}, {150, 120, 70, 255}, 512, 96);
        for (float s : {-1.0f, 1.0f}) {
            r.Draw(Shape::Cube, At(f, {0, 0.98f, s * (W + 0.008f)}, {L * 2 - 0.3f, 0.14f, 0.02f}), {40, 90, 170, 255});
            r.Draw(Shape::Cube, At(f, {0, 0.8f, s * (W + 0.008f)}, {L * 2 - 0.3f, 0.06f, 0.02f}), {120, 170, 220, 255});
            r.Draw(Shape::Quad, At(f, {-1.0f, 1.36f, s * (W + 0.012f)}, {2.8f, 0.44f, 1}, {0, s > 0 ? 0.0f : 180.0f, 0}), WHITE, Surface{&name});
        }
        r.Draw(Shape::Quad, At(f, {L + 0.03f, 3.02f, 0}, {W * 1.5f, 0.3f, 1}, {0, 90, 0}), WHITE, Surface{&dest, {1, 1}, 0.4f, 1.0f});
    }
    r.Draw(Shape::Cube, At(f, {L + 0.02f, 0.8f, 0}, {0.04f, 0.42f, 1.0f}), Shade(Paint(), 0.6f));                     // grille
    r.Draw(Shape::Cube, At(f, {L - 1.0f, 1.1f, W + 0.01f}, {0.95f, 1.3f, 0.03f}), {70, 80, 90, 255});                 // door
    for (float s : {-1.0f, 1.0f}) r.Draw(Shape::Cube, At(f, {L + 0.25f, 2.4f, s * (W + 0.16f)}, {0.08f, 0.45f, 0.25f}), {30, 30, 30, 255});
    r.Draw(Shape::Cube, At(f, {-1.5f, 3.3f, 0}, {1.6f, 0.2f, 1.2f}), Shade(Paint(), 0.85f));                          // roof AC
}

namespace {
// What every car has: mirrors, plates, handles and a grille.
void CarTrim(Renderer& r, const Matrix& f, const VehicleSpec& s, Color paint)
{
    const float L = s.halfLength, W = s.halfWidth;
    for (float z : {-1.0f, 1.0f}) {
        r.Draw(Shape::Cube, At(f, {s.cabinFront - 0.3f, s.bodyTop + 0.06f, z * (W + 0.09f)}, {0.12f, 0.12f, 0.18f}), Shade(paint, 0.8f));
        r.Draw(Shape::Cube, At(f, {s.cabinFront - 0.95f, s.bodyTop - 0.12f, z * (W + 0.01f)}, {0.16f, 0.03f, 0.03f}), {200, 200, 204, 255});
    }
    r.Draw(Shape::Cube, At(f, {L + 0.015f, s.bodyTop * 0.66f, 0}, {0.04f, 0.16f, W * 0.8f}), {32, 32, 36, 255});
    for (float x : {-1.0f, 1.0f}) r.Draw(Shape::Cube, At(f, {x * (L + 0.13f), s.bodyTop * 0.5f, 0}, {0.02f, 0.11f, 0.42f}), {240, 240, 236, 255});
}
} // namespace

Sedan::Sedan(Vector3 pos, float yawDeg, Color color) : Vehicle(kSedan, pos, yawDeg, color) {}
void Sedan::DrawDetails(AreaKit& kit, const Matrix& f) const
{
    CarTrim(kit.R(), f, kSedan, Paint());
    // Rounded bonnet and boot.
    kit.R().Draw(Shape::Sphere, At(f, {1.55f, 0.84f, 0}, {0.68f, 0.1f, 0.8f}), Paint());
    kit.R().Draw(Shape::Sphere, At(f, {-1.75f, 0.85f, 0}, {0.48f, 0.09f, 0.8f}), Paint());
}

Hatchback::Hatchback(Vector3 pos, float yawDeg, Color color) : Vehicle(kHatch, pos, yawDeg, color) {}
void Hatchback::DrawDetails(AreaKit& kit, const Matrix& f) const
{
    CarTrim(kit.R(), f, kHatch, Paint());
    kit.R().Draw(Shape::Sphere, At(f, {1.3f, 0.84f, 0}, {0.55f, 0.12f, 0.74f}), Paint());
    kit.R().Draw(Shape::Cube, At(f, {-1.82f, 1.5f, 0}, {0.3f, 0.05f, 1.3f}), Shade(Paint(), 0.7f));   // little spoiler
}

PickupTruck::PickupTruck(Vector3 pos, float yawDeg, Color color) : Vehicle(kPickup, pos, yawDeg, color) {}
void PickupTruck::DrawDetails(AreaKit& kit, const Matrix& f) const
{
    CarTrim(kit.R(), f, kPickup, Paint());
    const Color rim = Shade(Paint(), 0.85f);
    for (float z : {-0.9f, 0.9f}) kit.R().Draw(Shape::Cube, At(f, {-1.45f, 1.2f, z}, {2.3f, 0.26f, 0.09f}), rim);   // load bed
    kit.R().Draw(Shape::Cube, At(f, {-2.55f, 1.2f, 0}, {0.09f, 0.26f, 1.8f}), rim);
    kit.R().Draw(Shape::Cube, At(f, {-1.4f, 1.1f, 0}, {2.2f, 0.03f, 1.7f}), {44, 44, 48, 255});
    kit.R().Draw(Shape::Cube, At(f, {-1.2f, 1.3f, 0.2f}, {0.6f, 0.4f, 0.6f}), {150, 112, 70, 255});               // a crate
}

// =================================================================== fleet
Fleet::List& Fleet::For(int area, const std::vector<VehicleSpot>& spots)
{
    const auto it = byArea_.find(area);
    if (it != byArea_.end()) return it->second;
    List list;
    for (const VehicleSpot& s : spots) list.push_back(Vehicle::Make(s));
    return byArea_.emplace(area, std::move(list)).first->second;
}
