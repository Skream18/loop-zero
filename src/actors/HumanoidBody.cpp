#include "actors/HumanoidBody.h"

#include "core/Transform.h"
#include "raymath.h"

#include <cmath>

namespace {

constexpr float UpperArm = 0.28f;
constexpr float Forearm = 0.255f;
constexpr float Thigh = 0.44f;
constexpr float Shin = 0.44f;

Matrix Rx(float deg) { return MatrixRotateX(deg * DEG2RAD); }
Matrix Ry(float deg) { return MatrixRotateY(deg * DEG2RAD); }
Matrix Rz(float deg) { return MatrixRotateZ(deg * DEG2RAD); }
Matrix T(float x, float y, float z) { return MatrixTranslate(x, y, z); }
Matrix Mul(const Matrix& a, const Matrix& b) { return MatrixMultiply(a, b); }

// Draw a shape given in a joint's local space.
void Part(Renderer& r, Shape s, const Matrix& frame, Vector3 c, Vector3 size, Color col, Vector3 rot = {0, 0, 0},
          const Surface& sf = {})
{
    r.Draw(s, Mul(xf::Compose(c, size, rot), frame), col, sf);
}

Color Shade(Color c, float k)
{
    auto f = [k](unsigned char v) { return static_cast<unsigned char>(Clamp(v * k, 0.0f, 255.0f)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}

} // namespace

HumanoidBody::HumanoidBody(const Appearance& look, const TextureBank& textures) : look_(look), textures_(textures) {}

// ------------------------------------------------------------------ skeleton
BodyFrames HumanoidBody::Solve(const Matrix& root, const Pose& p) const
{
    BodyFrames f{};
    const Matrix scaled = Mul(MatrixScale(look_.height, look_.height, look_.height), root);
    f.pelvis = Mul(T(0, p.pelvisY, p.pelvisZ), scaled);
    f.spine = Mul(Mul(Mul(Rx(p.spinePitch), Rz(p.spineRoll)), Mul(Ry(p.torsoYaw), T(0, 0.05f, 0))), f.pelvis);
    f.head = Mul(Mul(Mul(Rx(p.headPitch), Rz(p.headRoll)), Mul(Ry(p.headYaw), T(0, 0.52f, 0))), f.spine);
    for (int i = 0; i < 2; ++i) {
        const float s = (i == 0) ? -1.0f : 1.0f;
        const ArmPose& a = p.arm[i];
        const Matrix arm = Mul(Mul(Mul(Ry(a.twist * s), Rx(a.pitch)), Mul(Rz(a.abduct * s), T(s * 0.19f * look_.shoulderWidth, 0.41f, 0))), f.spine);
        const Matrix elbow = Mul(Mul(Rx(a.elbow), T(0, -UpperArm, 0)), arm);
        f.hand[i] = Mul(T(0, -Forearm, 0), elbow);
    }
    return f;
}

BodyFrames HumanoidBody::Draw(Renderer& r, const Matrix& root, const Pose& p, HeldItem leftHand, HeldItem rightHand) const
{
    BodyFrames f = Solve(root, p);
    DrawTorso(r, f.pelvis, f.spine);
    DrawHead(r, f.head, p);
    DrawArm(r, f.spine, p.arm[0], 0, leftHand, f.hand[0]);
    DrawArm(r, f.spine, p.arm[1], 1, rightHand, f.hand[1]);
    DrawLeg(r, f.pelvis, p.leg[0], 0);
    DrawLeg(r, f.pelvis, p.leg[1], 1);
    return f;
}

// --------------------------------------------------------------------- torso
void HumanoidBody::DrawTorso(Renderer& r, const Matrix& pelvis, const Matrix& spine) const
{
    const Appearance& L = look_;
    const float sw = L.shoulderWidth;
    const Surface cloth{&textures_.Fabric(), {3, 3}};

    // Hips (trousers) and belt.
    Part(r, Shape::Sphere, pelvis, {0, 0.03f, 0}, {0.165f * sw, 0.12f, 0.115f}, L.pants, {}, cloth);
    if (L.belt) {
        Part(r, Shape::Cylinder, pelvis, {0, 0.06f, 0}, {0.158f * sw, 0.04f, 0.112f}, L.beltColor);
        Part(r, Shape::Cube, pelvis, {0, 0.08f, -0.112f}, {0.038f, 0.03f, 0.008f}, {196, 160, 70, 255});
    }

    // Chest and shoulders.
    const Color top = L.shirt;
    Part(r, Shape::Cylinder, spine, {0, -0.03f, 0}, {0.152f * sw, 0.45f, 0.1f}, top, {}, cloth);
    Part(r, Shape::Sphere, spine, {0, 0.32f, 0}, {0.182f * sw, 0.135f, 0.112f}, top, {}, cloth);
    for (float s : {-1.0f, 1.0f}) {
        Part(r, Shape::Sphere, spine, {s * 0.17f * sw, 0.39f, 0}, {0.07f, 0.06f, 0.07f}, top, {}, cloth);
    }
    // Neck.
    Part(r, Shape::Cylinder, spine, {0, 0.4f, 0.005f}, {0.046f, 0.13f, 0.046f}, L.skin);

    switch (L.top) {
    case Top::Jersey:
        // V-neck trim, the "10" on the back and the chest, and a small crest.
        for (float s : {-1.0f, 1.0f}) {
            Part(r, Shape::Cube, spine, {s * 0.028f, 0.405f, -0.098f}, {0.014f, 0.085f, 0.012f}, L.trim, {0, 0, s * -28});
            Part(r, Shape::Cube, spine, {s * 0.07f, 0.44f, -0.02f}, {0.07f, 0.014f, 0.16f}, L.trim, {0, s * 30, 0});
        }
        Part(r, Shape::Quad, spine, {0, 0.24f, 0.104f}, {0.17f, 0.17f, 1}, WHITE, {}, Surface{&textures_.Jersey10()});
        Part(r, Shape::Quad, spine, {0.075f, 0.27f, -0.111f}, {0.075f, 0.075f, 1}, WHITE, {0, 180, 0},
             Surface{&textures_.Jersey10()});
        Part(r, Shape::Sphere, spine, {-0.075f, 0.29f, -0.108f}, {0.018f, 0.018f, 0.005f}, {235, 235, 235, 255});
        break;
    case Top::ButtonShirt:
        Part(r, Shape::Cube, spine, {0, 0.18f, -0.104f}, {0.01f, 0.36f, 0.006f}, Shade(top, 0.88f));
        Part(r, Shape::Cube, spine, {-0.07f, 0.28f, -0.108f}, {0.06f, 0.06f, 0.004f}, Shade(top, 0.94f));
        for (float s : {-1.0f, 1.0f}) {
            Part(r, Shape::Cube, spine, {s * 0.035f, 0.43f, -0.07f}, {0.05f, 0.012f, 0.06f}, Shade(top, 1.05f),
                 {-20, s * 25, s * 12});
        }
        break;
    case Top::Polo:
        for (float s : {-1.0f, 1.0f}) {
            Part(r, Shape::Cube, spine, {s * 0.04f, 0.43f, -0.06f}, {0.06f, 0.012f, 0.07f}, Shade(top, 1.2f),
                 {-18, s * 25, s * 10});
        }
        Part(r, Shape::Cube, spine, {0, 0.37f, -0.104f}, {0.02f, 0.09f, 0.005f}, Shade(top, 1.25f));
        Part(r, Shape::Sphere, spine, {-0.075f, 0.3f, -0.108f}, {0.012f, 0.016f, 0.004f}, {235, 235, 235, 255});
        Part(r, Shape::Sphere, spine, {0.08f, 0.3f, -0.108f}, {0.024f, 0.02f, 0.004f}, {40, 150, 70, 255});
        Part(r, Shape::Sphere, spine, {0.08f, 0.3f, -0.11f}, {0.012f, 0.012f, 0.004f}, {230, 120, 40, 255});
        break;
    case Top::Blazer:
        Part(r, Shape::Cube, spine, {0, 0.3f, -0.102f}, {0.085f, 0.24f, 0.006f}, L.trim);
        Part(r, Shape::Cube, spine, {0, 0.29f, -0.107f}, {0.026f, 0.22f, 0.004f}, {120, 30, 40, 255});
        for (float s : {-1.0f, 1.0f}) {
            Part(r, Shape::Cube, spine, {s * 0.06f, 0.33f, -0.106f}, {0.03f, 0.2f, 0.006f}, Shade(top, 0.85f),
                 {0, 0, s * 16});
        }
        Part(r, Shape::Sphere, spine, {0, 0.12f, -0.104f}, {0.008f, 0.008f, 0.004f}, {40, 30, 20, 255});
        break;
    }
}

// ---------------------------------------------------------------------- head
void HumanoidBody::DrawHead(Renderer& r, const Matrix& h, const Pose& p) const
{
    const Appearance& L = look_;
    const Color skin = L.skin;
    const Color skinDark = Shade(skin, 0.88f);

    Part(r, Shape::Sphere, h, {0, 0.12f, 0.005f}, {0.1f, 0.123f, 0.11f}, skin);               // skull
    Part(r, Shape::Sphere, h, {0, 0.065f, -0.018f}, {0.083f, 0.075f, 0.088f}, L.stubble ? skinDark : skin);  // jaw
    for (float s : {-1.0f, 1.0f}) {
        Part(r, Shape::Sphere, h, {s * 0.1f, 0.115f, 0.0f}, {0.016f, 0.03f, 0.018f}, skinDark);  // ears
        // Eyes: white + dark iris.
        Part(r, Shape::Sphere, h, {s * 0.036f, 0.134f, -0.094f}, {0.018f, 0.011f, 0.008f}, {240, 236, 230, 255});
        Part(r, Shape::Sphere, h, {s * 0.036f, 0.134f, -0.1f}, {0.0085f, 0.0085f, 0.004f}, {40, 28, 22, 255});
        // Eyebrows move with the expression.
        const float lift = p.browRaise * 0.011f;
        Part(r, Shape::Cube, h, {s * 0.037f, 0.161f + lift, -0.101f}, {0.034f, 0.0075f, 0.01f}, Shade(L.hairColor, 0.8f),
             {0, 0, s * (-6.0f - p.browRaise * 9.0f)});
    }
    Part(r, Shape::Sphere, h, {0, 0.108f, -0.108f}, {0.016f, 0.026f, 0.022f}, skinDark);       // nose

    // Mouth: wider with a smile, taller when open.
    const Color lips{120, 62, 58, 255};
    Part(r, Shape::Cube, h, {0, 0.064f, -0.098f}, {0.036f + p.smile * 0.012f, 0.006f + p.mouthOpen * 0.016f, 0.012f},
         p.mouthOpen > 0.2f ? Color{70, 30, 30, 255} : lips);
    if (p.smile > 0.2f) {
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Cube, h, {s * 0.022f, 0.07f, -0.096f}, {0.008f, 0.004f, 0.01f}, lips, {0, 0, s * 30});
    }

    if (L.beard) {
        Part(r, Shape::Sphere, h, {0, 0.05f, -0.022f}, {0.09f, 0.07f, 0.082f}, L.hairColor);
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Cube, h, {s * 0.086f, 0.095f, -0.01f}, {0.012f, 0.06f, 0.05f}, L.hairColor);
        // Keep the mouth visible on top of the beard.
        Part(r, Shape::Cube, h, {0, 0.064f, -0.104f}, {0.034f + p.smile * 0.01f, 0.006f + p.mouthOpen * 0.016f, 0.004f},
             p.mouthOpen > 0.2f ? Color{70, 30, 30, 255} : lips);
    }
    if (L.moustache || L.beard) {
        Part(r, Shape::Cube, h, {0, 0.081f, -0.104f}, {0.05f, 0.012f, 0.012f}, L.hairColor);
    }
    if (L.glasses) {
        const Color rim{30, 30, 34, 255};
        for (float s : {-1.0f, 1.0f}) {
            const float x = s * 0.037f;
            Part(r, Shape::Cube, h, {x, 0.148f, -0.112f}, {0.04f, 0.004f, 0.004f}, rim);
            Part(r, Shape::Cube, h, {x, 0.121f, -0.112f}, {0.04f, 0.004f, 0.004f}, rim);
            Part(r, Shape::Cube, h, {x + s * 0.02f, 0.134f, -0.112f}, {0.004f, 0.03f, 0.004f}, rim);
            Part(r, Shape::Cube, h, {x - s * 0.02f, 0.134f, -0.112f}, {0.004f, 0.03f, 0.004f}, rim);
            Part(r, Shape::Cube, h, {s * 0.08f, 0.142f, -0.06f}, {0.004f, 0.004f, 0.1f}, rim);
        }
        Part(r, Shape::Cube, h, {0, 0.14f, -0.112f}, {0.016f, 0.004f, 0.004f}, rim);
    }
    DrawHair(r, h);
}

void HumanoidBody::DrawHair(Renderer& r, const Matrix& h) const
{
    const Appearance& L = look_;
    const Color hc = L.hairColor;
    switch (L.hair) {
    case HairStyle::Curly:
    case HairStyle::CurlyFull: {
        const bool full = (L.hair == HairStyle::CurlyFull);
        Part(r, Shape::Sphere, h, {0, 0.165f, 0.012f}, {0.106f, 0.085f, 0.114f}, hc);
        Part(r, Shape::Sphere, h, {0, 0.13f, 0.04f}, {0.104f, 0.1f, 0.09f}, hc);  // back of the head
        // Curls: small blobs spread over the top in a fixed pattern.
        const int rings = full ? 3 : 2;
        for (int ring = 0; ring < rings; ++ring) {
            const int count = 7 + ring * 4;
            const float elev = (70.0f - ring * 24.0f) * DEG2RAD;
            for (int i = 0; i < count; ++i) {
                const float az = (i * 360.0f / count + ring * 17.0f) * DEG2RAD;
                const float rr = full ? 0.118f : 0.108f;
                const Vector3 c{std::cos(az) * std::cos(elev) * rr, 0.155f + std::sin(elev) * rr * 0.8f,
                                std::sin(az) * std::cos(elev) * rr + 0.012f};
                if (c.z < -0.075f && c.y < 0.2f) continue;   // keep the forehead clear
                const float b = full ? 0.04f : 0.034f;
                Part(r, Shape::Sphere, h, c, {b, b * 0.9f, b}, Shade(hc, 0.9f + 0.2f * ((i + ring) % 2)));
            }
        }
        Part(r, Shape::Sphere, h, {0, 0.24f, 0.0f}, {0.06f, 0.035f, 0.06f}, hc);
        break;
    }
    case HairStyle::Cap:
        Part(r, Shape::Sphere, h, {0, 0.12f, 0.03f}, {0.104f, 0.095f, 0.095f}, hc);       // short hair below the cap
        Part(r, Shape::Sphere, h, {0, 0.175f, 0.008f}, {0.112f, 0.08f, 0.12f}, L.capColor);
        Part(r, Shape::Cube, h, {0, 0.178f, -0.135f}, {0.15f, 0.012f, 0.1f}, Shade(L.capColor, 0.9f), {-8, 0, 0});
        Part(r, Shape::Sphere, h, {0, 0.255f, 0.008f}, {0.012f, 0.008f, 0.012f}, Shade(L.capColor, 0.8f));
        break;
    case HairStyle::ShortGrey:
        Part(r, Shape::Sphere, h, {0, 0.175f, 0.02f}, {0.104f, 0.062f, 0.108f}, hc);
        Part(r, Shape::Sphere, h, {0, 0.13f, 0.05f}, {0.104f, 0.09f, 0.075f}, hc);
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, h, {s * 0.092f, 0.14f, 0.015f}, {0.02f, 0.045f, 0.05f}, hc);
        break;
    }
}

// ---------------------------------------------------------------------- arms
void HumanoidBody::DrawArm(Renderer& r, const Matrix& spine, const ArmPose& a, int side, HeldItem item, Matrix& handOut) const
{
    const Appearance& L = look_;
    const float s = (side == 0) ? -1.0f : 1.0f;
    const Matrix arm = Mul(Mul(Mul(Ry(a.twist * s), Rx(a.pitch)), Mul(Rz(a.abduct * s), T(s * 0.19f * L.shoulderWidth, 0.41f, 0))), spine);
    const Matrix elbow = Mul(Mul(Rx(a.elbow), T(0, -UpperArm, 0)), arm);
    const Matrix hand = Mul(T(0, -Forearm, 0), elbow);
    handOut = hand;

    const Surface cloth{&textures_.Fabric(), {2, 2}};
    const Color shirt = L.shirt;

    // Upper arm.
    if (L.sleeves == Sleeves::Short) {
        Part(r, Shape::Cylinder, arm, {0, -UpperArm, 0}, {0.043f, UpperArm, 0.043f}, L.skin);
        Part(r, Shape::Cylinder, arm, {0, -0.15f, 0}, {0.058f, 0.16f, 0.058f}, shirt, {}, cloth);
        Part(r, Shape::Cylinder, arm, {0, -0.16f, 0}, {0.06f, 0.025f, 0.06f}, L.top == Top::Jersey ? L.trim : shirt);
    } else {
        Part(r, Shape::Cylinder, arm, {0, -UpperArm, 0}, {0.05f, UpperArm, 0.05f}, shirt, {}, cloth);
    }
    Part(r, Shape::Sphere, elbow, {0, 0, 0}, {0.043f, 0.043f, 0.043f}, L.sleeves == Sleeves::Short ? L.skin : shirt);

    // Forearm.
    if (L.sleeves == Sleeves::Long) {
        Part(r, Shape::Cylinder, elbow, {0, -Forearm, 0}, {0.043f, Forearm, 0.043f}, shirt, {}, cloth);
        Part(r, Shape::Cylinder, elbow, {0, -Forearm + 0.005f, 0}, {0.03f, 0.02f, 0.03f}, L.trim);  // shirt cuff
    } else {
        Part(r, Shape::Cylinder, elbow, {0, -Forearm, 0}, {0.036f, Forearm, 0.036f}, L.skin);
        if (L.sleeves == Sleeves::Rolled)
            Part(r, Shape::Cylinder, elbow, {0, -0.07f, 0}, {0.05f, 0.075f, 0.05f}, shirt, {}, cloth);
    }
    if (L.watchLeft && side == 0) {
        Part(r, Shape::Cylinder, elbow, {0, -Forearm + 0.02f, 0}, {0.04f, 0.022f, 0.04f}, L.watchColor);
    }

    // Hand (a slightly flattened mitten with a thumb).
    Part(r, Shape::Sphere, hand, {0, -0.045f, -0.004f}, {0.034f, 0.058f, 0.022f}, L.skin);
    Part(r, Shape::Sphere, hand, {-s * 0.026f, -0.03f, -0.014f}, {0.012f, 0.026f, 0.012f}, L.skin, {0, 0, s * 25});
    DrawItem(r, hand, item);
}

void HumanoidBody::DrawItem(Renderer& r, const Matrix& hand, HeldItem item) const
{
    switch (item) {
    case HeldItem::None:
        break;
    case HeldItem::Marker:
        Part(r, Shape::Cylinder, hand, {0, -0.05f, -0.07f}, {0.011f, 0.13f, 0.011f}, {245, 245, 245, 255}, {90, 0, 0});
        Part(r, Shape::Cylinder, hand, {0, -0.05f, -0.2f}, {0.012f, 0.025f, 0.012f}, {30, 60, 170, 255}, {90, 0, 0});
        break;
    case HeldItem::Pen:
        Part(r, Shape::Cylinder, hand, {0, -0.06f, -0.06f}, {0.005f, 0.13f, 0.005f}, {30, 50, 140, 255}, {70, 0, 0});
        break;
    case HeldItem::TeaCup:
        Part(r, Shape::Cylinder, hand, {0, -0.09f, -0.04f}, {0.038f, 0.085f, 0.038f}, {246, 244, 238, 255});
        Part(r, Shape::Cylinder, hand, {0, -0.01f, -0.04f}, {0.034f, 0.004f, 0.034f}, {150, 98, 60, 255});
        break;
    }
}

// ---------------------------------------------------------------------- legs
void HumanoidBody::DrawLeg(Renderer& r, const Matrix& pelvis, const LegPose& g, int side) const
{
    const Appearance& L = look_;
    const float s = (side == 0) ? -1.0f : 1.0f;
    const Matrix thigh = Mul(Mul(Rx(g.hip), Mul(Rz(g.abduct * s), T(s * 0.09f, 0, 0))), pelvis);
    const Matrix knee = Mul(Mul(Rx(g.knee), T(0, -Thigh, 0)), thigh);
    const Surface cloth{&textures_.Fabric(), {2, 3}};

    Part(r, Shape::Cylinder, thigh, {0, -Thigh, 0}, {0.074f, Thigh, 0.074f}, L.pants, {}, cloth);
    Part(r, Shape::Sphere, knee, {0, 0, 0}, {0.066f, 0.066f, 0.066f}, L.pants, {}, cloth);
    Part(r, Shape::Cylinder, knee, {0, -Shin + 0.03f, 0}, {0.06f, Shin - 0.03f, 0.06f}, L.pants, {}, cloth);
    if (L.cargoPockets) {
        Part(r, Shape::Cube, thigh, {s * 0.07f, -0.27f, 0.0f}, {0.025f, 0.13f, 0.1f}, Shade(L.pants, 1.15f));
    }
    // Shoe with a lighter sole.
    Part(r, Shape::Cube, knee, {0, -Shin + 0.035f, -0.045f}, {0.095f, 0.07f, 0.25f}, L.shoes);
    Part(r, Shape::Sphere, knee, {0, -Shin + 0.035f, -0.16f}, {0.048f, 0.035f, 0.05f}, L.shoes);
    Part(r, Shape::Cube, knee, {0, -Shin + 0.006f, -0.05f}, {0.1f, 0.014f, 0.27f}, L.soles);
}
