#include "roam/Throwables.h"

#include "core/Transform.h"

#include <algorithm>
#include <cmath>

const char* Throwable::Name() const
{
    switch (kind) {
    case ThrowKind::Bottle: return "plastic bottle";
    case ThrowKind::Can: return "empty can";
    case ThrowKind::Ball: return "tennis ball";
    default: return "stone";
    }
}

Throwable Throwable::Make(ThrowKind kind, Vector3 at, float v)
{
    Throwable t;
    t.kind = kind;
    switch (kind) {
    case ThrowKind::Stone: {
        t.radius = 0.06f + 0.035f * v;
        const unsigned char g = static_cast<unsigned char>(120 + 50 * v);
        t.color = {g, static_cast<unsigned char>(g - 6), static_cast<unsigned char>(g - 16), 255};
        break;
    }
    case ThrowKind::Bottle:
        t.radius = 0.05f;
        t.bounce = 0.42f;
        t.rollDrag = 3.2f;
        t.color = {130, 190, 205, 255};
        break;
    case ThrowKind::Can:
        t.radius = 0.045f;
        t.bounce = 0.4f;
        t.rollDrag = 2.8f;
        t.color = {200, 44, 48, 255};
        break;
    case ThrowKind::Ball:
        t.radius = 0.06f;
        t.bounce = 0.72f;
        t.rollDrag = 2.0f;
        t.color = {206, 224, 54, 255};
        break;
    }
    t.pos = {at.x, at.y + t.radius, at.z};
    t.home = t.pos;
    t.rot = QuaternionFromEuler(v * 3.0f, v * 11.0f, v * 7.0f);
    return t;
}

void StepThrowable(Throwable& t, float dt, const ThrowWorld& w, std::vector<Impact>& impacts)
{
    if (t.held || t.resting) return;
    t.vel.y -= 9.81f * dt;
    t.vel = Vector3Scale(t.vel, 1.0f / (1.0f + 0.04f * dt));
    t.pos = Vector3Add(t.pos, Vector3Scale(t.vel, dt));

    auto bounceOff = [&](Vector3 n, float speed, bool ground) {
        t.vel = Vector3Add(t.vel, Vector3Scale(n, speed * (1.0f + t.bounce)));
        const Vector3 along = Vector3Subtract(t.vel, Vector3Scale(n, Vector3DotProduct(t.vel, n)));
        t.vel = Vector3Subtract(t.vel, Vector3Scale(along, 0.3f));   // scraping
        if (speed > 1.2f) impacts.push_back({Vector3Subtract(t.pos, Vector3Scale(n, t.radius)), n, speed, t.kind, ground});
    };

    // Solid boxes (buildings, buses, cars...).
    for (const BoundingBox& b : *w.solid) {
        const Vector3 c{Clamp(t.pos.x, b.min.x, b.max.x), Clamp(t.pos.y, b.min.y, b.max.y), Clamp(t.pos.z, b.min.z, b.max.z)};
        Vector3 d = Vector3Subtract(t.pos, c);
        const float dist = Vector3Length(d);
        if (dist >= t.radius) continue;
        Vector3 n;
        if (dist > 1e-5f) {
            n = Vector3Scale(d, 1.0f / dist);
            t.pos = Vector3Add(c, Vector3Scale(n, t.radius));
        } else {
            // Centre is inside: leave through the nearest face.
            const float depth[5] = {t.pos.x - b.min.x, b.max.x - t.pos.x, t.pos.z - b.min.z, b.max.z - t.pos.z, b.max.y - t.pos.y};
            const Vector3 normals[5] = {{-1, 0, 0}, {1, 0, 0}, {0, 0, -1}, {0, 0, 1}, {0, 1, 0}};
            const int i = static_cast<int>(std::min_element(depth, depth + 5) - depth);
            n = normals[i];
            t.pos = Vector3Add(t.pos, Vector3Scale(n, depth[i] + t.radius));
        }
        const float into = -Vector3DotProduct(t.vel, n);
        if (into > 0.0f) bounceOff(n, into, false);
    }
    // Edges of the area.
    const float r = t.radius;
    if (t.pos.x < w.bounds.min.x + r) { t.pos.x = w.bounds.min.x + r; if (t.vel.x < 0) bounceOff({1, 0, 0}, -t.vel.x, false); }
    if (t.pos.x > w.bounds.max.x - r) { t.pos.x = w.bounds.max.x - r; if (t.vel.x > 0) bounceOff({-1, 0, 0}, t.vel.x, false); }
    if (t.pos.z < w.bounds.min.z + r) { t.pos.z = w.bounds.min.z + r; if (t.vel.z < 0) bounceOff({0, 0, 1}, -t.vel.z, false); }
    if (t.pos.z > w.bounds.max.z - r) { t.pos.z = w.bounds.max.z - r; if (t.vel.z > 0) bounceOff({0, 0, -1}, t.vel.z, false); }

    // The ground: bounce while fast, then roll.
    const float floor = w.ground(t.pos.x, t.pos.z) + r;
    bool rolling = false;
    if (t.pos.y <= floor) {
        t.pos.y = floor;
        if (t.vel.y < -1.0f) {
            bounceOff({0, 1, 0}, -t.vel.y, true);
        } else {
            t.vel.y = 0.0f;
            rolling = true;
        }
    }
    const float flat = std::sqrt(t.vel.x * t.vel.x + t.vel.z * t.vel.z);
    if (rolling) {
        const float keep = flat > 0.0f ? std::max(0.0f, flat - t.rollDrag * dt) / flat : 0.0f;
        t.vel.x *= keep;
        t.vel.z *= keep;
        t.spin = {t.vel.z / r, 0.0f, -t.vel.x / r};
    }
    const float turn = Vector3Length(t.spin);
    if (turn > 0.01f)
        t.rot = QuaternionMultiply(QuaternionFromAxisAngle(Vector3Scale(t.spin, 1.0f / turn), turn * dt), t.rot);

    // Come to rest.
    t.still = (rolling && flat < 0.08f) ? t.still + dt : 0.0f;
    if (t.still > 0.2f) {
        t.resting = true;
        t.vel = t.spin = {0, 0, 0};
        t.still = t.lying = 0.0f;
    }
}

void DrawThrowable(Renderer& r, const Throwable& t)
{
    const Matrix frame = MatrixMultiply(QuaternionToMatrix(t.rot), MatrixTranslate(t.pos.x, t.pos.y, t.pos.z));
    auto part = [&](Shape s, Vector3 c, Vector3 size, Color col, Vector3 rot = {0, 0, 0}) {
        r.Draw(s, MatrixMultiply(xf::Compose(c, size, rot), frame), col);
    };
    const float k = t.radius;
    switch (t.kind) {
    case ThrowKind::Stone:   // two overlapping lumps look less like a ball
        part(Shape::Sphere, {0, 0, 0}, {k * 1.15f, k * 0.8f, k * 0.95f}, t.color);
        part(Shape::Sphere, {k * 0.35f, k * 0.15f, k * 0.2f}, {k * 0.75f, k * 0.7f, k * 0.8f}, t.color);
        break;
    case ThrowKind::Bottle:   // lying on its side
        part(Shape::Cylinder, {-0.1f, 0, 0}, {0.04f, 0.17f, 0.04f}, t.color, {0, 0, -90});
        part(Shape::Cylinder, {0.07f, 0, 0}, {0.018f, 0.05f, 0.018f}, t.color, {0, 0, -90});
        part(Shape::Cylinder, {0.11f, 0, 0}, {0.021f, 0.02f, 0.021f}, {40, 90, 190, 255}, {0, 0, -90});
        break;
    case ThrowKind::Can:
        part(Shape::Cylinder, {-0.06f, 0, 0}, {0.036f, 0.12f, 0.036f}, t.color, {0, 0, -90});
        part(Shape::Cylinder, {-0.065f, 0, 0}, {0.033f, 0.13f, 0.033f}, {196, 198, 202, 255}, {0, 0, -90});
        break;
    case ThrowKind::Ball:
        part(Shape::Sphere, {0, 0, 0}, {k, k, k}, t.color);
        part(Shape::Cylinder, {0, -0.004f, 0}, {k * 1.02f, 0.008f, k * 1.02f}, {240, 240, 236, 255});
        break;
    }
}

// ============================================================== particles
void Particles::Puff(Vector3 pos, Vector3 n, Color color, int count, float speed)
{
    auto rnd = [](float lo, float hi) { return lo + (hi - lo) * static_cast<float>(GetRandomValue(0, 1000)) / 1000.0f; };
    if (list_.size() > 300) return;
    for (int i = 0; i < count; ++i) {
        const Vector3 scatter{rnd(-1, 1), rnd(-0.2f, 1), rnd(-1, 1)};
        const Vector3 dir = Vector3Normalize(Vector3Add(n, scatter));
        const float life = rnd(0.35f, 0.8f);
        list_.push_back({pos, Vector3Scale(dir, rnd(0.3f, 1.0f) * speed), life, life, rnd(0.02f, 0.055f), color});
    }
}

void Particles::Shards(Vector3 pos, Vector3 n, int count)
{
    auto rnd = [](float lo, float hi) { return lo + (hi - lo) * static_cast<float>(GetRandomValue(0, 1000)) / 1000.0f; };
    for (int i = 0; i < count && list_.size() < 400; ++i) {
        const Vector3 at{pos.x + rnd(-0.4f, 0.4f), pos.y + rnd(-0.3f, 0.3f), pos.z + rnd(-0.4f, 0.4f)};
        const Vector3 dir = Vector3Normalize(Vector3Add(n, {rnd(-0.8f, 0.8f), rnd(-0.2f, 0.9f), rnd(-0.8f, 0.8f)}));
        const float life = rnd(1.2f, 3.0f);
        list_.push_back({at, Vector3Scale(dir, rnd(0.8f, 3.2f)), life, life, rnd(0.025f, 0.07f), {196, 226, 236, 255}, true});
    }
}

void Particles::Update(float dt)
{
    for (P& p : list_) {
        p.life -= dt;
        if (p.glass) {   // glass falls and stays on the ground for a moment
            p.vel.y -= 9.8f * dt;
            p.pos = Vector3Add(p.pos, Vector3Scale(p.vel, dt));
            if (p.pos.y < 0.06f) {
                p.pos.y = 0.06f;
                p.vel = {0, 0, 0};
            }
            continue;
        }
        p.vel.y -= 3.0f * dt;
        p.vel = Vector3Scale(p.vel, 1.0f / (1.0f + 2.0f * dt));
        p.pos = Vector3Add(p.pos, Vector3Scale(p.vel, dt));
    }
    list_.erase(std::remove_if(list_.begin(), list_.end(), [](const P& p) { return p.life <= 0.0f; }), list_.end());
}

void Particles::Draw(Renderer& r) const
{
    for (const P& p : list_) {
        if (p.glass) {
            const float turn = p.life * 400.0f * (p.vel.y != 0.0f ? 1.0f : 0.0f) + p.size * 9000.0f;
            r.Draw(Shape::Cube, xf::Compose(p.pos, {p.size, 0.006f, p.size * 0.6f}, {turn, turn * 0.7f, 0}), p.color, Surface{nullptr, {1, 1}, 0.25f, 1.0f, 1.0f, false});
            continue;
        }
        const float a = p.life / p.maxLife, s = p.size * (2.0f - a);
        Color c = p.color;
        c.a = static_cast<unsigned char>(200.0f * a);
        r.Draw(Shape::Sphere, xf::Compose(p.pos, {s, s, s}), c);
    }
}
