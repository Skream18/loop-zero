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

BodyFrames HumanoidBody::Draw(Renderer& r, const Matrix& root, const Pose& p, HeldItem leftHand, HeldItem rightHand,
                              bool hideHead) const
{
    BodyFrames f = Solve(root, p);
    DrawTorso(r, f.pelvis, f.spine);
    if (!hideHead) DrawHead(r, f.head, p);   // hidden when you look out through these eyes
    DrawArm(r, f.spine, p.arm[0], 0, leftHand, f.hand[0]);
    DrawArm(r, f.spine, p.arm[1], 1, rightHand, f.hand[1]);
    DrawLeg(r, f.pelvis, p.leg[0], 0);
    DrawLeg(r, f.pelvis, p.leg[1], 1);
    return f;
}

// --------------------------------------------------------------------- torso
// The torso is a stack of overlapping ellipsoids, so it has no hard edges.
void HumanoidBody::DrawTorso(Renderer& r, const Matrix& pelvis, const Matrix& spine) const
{
    const Appearance& L = look_;
    const float sw = L.shoulderWidth;
    const Surface cloth{&textures_.Fabric(), {3, 3}};
    const Color top = L.shirt;

    // Hips (trousers) and belt.
    Part(r, Shape::Sphere, pelvis, {0, 0.03f, 0.005f}, {0.158f * sw, 0.125f, 0.108f}, L.pants, {}, cloth);
    if (L.belt) {
        Part(r, Shape::Sphere, pelvis, {0, 0.075f, 0.0f}, {0.152f * sw, 0.026f, 0.104f}, L.beltColor);
        Part(r, Shape::Sphere, pelvis, {0, 0.075f, -0.102f}, {0.02f, 0.016f, 0.006f}, {196, 160, 70, 255});
    }

    // Waist -> belly -> chest -> shoulder yoke.
    Part(r, Shape::Sphere, spine, {0, 0.07f, 0.0f}, {0.146f * sw, 0.13f, 0.096f}, top, {}, cloth);
    Part(r, Shape::Sphere, spine, {0, 0.19f, 0.0f}, {0.152f * sw, 0.15f, 0.1f}, top, {}, cloth);
    Part(r, Shape::Sphere, spine, {0, 0.31f, 0.0f}, {0.172f * sw, 0.14f, 0.106f}, top, {}, cloth);
    Part(r, Shape::Sphere, spine, {0, 0.385f, 0.004f}, {0.19f * sw, 0.065f, 0.088f}, top, {}, cloth);
    // Neck (its ends are hidden inside the yoke and the head).
    Part(r, Shape::Cylinder, spine, {0, 0.38f, 0.008f}, {0.044f, 0.16f, 0.044f}, L.skin);

    switch (L.top) {
    case Top::Jersey:
        // V-neck trim, the "10" on the back and the chest, and a small crest.
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, spine, {s * 0.03f, 0.405f, -0.083f}, {0.008f, 0.05f, 0.012f}, L.trim, {0, 0, s * -30});
        Part(r, Shape::Quad, spine, {0, 0.24f, 0.106f}, {0.16f, 0.16f, 1}, WHITE, {}, Surface{&textures_.Jersey10()});
        Part(r, Shape::Quad, spine, {0.07f, 0.29f, -0.106f}, {0.07f, 0.07f, 1}, WHITE, {0, 180, 0},
             Surface{&textures_.Jersey10()});
        Part(r, Shape::Sphere, spine, {-0.07f, 0.3f, -0.103f}, {0.016f, 0.016f, 0.004f}, {235, 235, 235, 255});
        break;
    case Top::ButtonShirt:
        Part(r, Shape::Sphere, spine, {0, 0.2f, -0.099f}, {0.006f, 0.2f, 0.004f}, Shade(top, 0.86f));
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, spine, {s * 0.035f, 0.425f, -0.05f}, {0.04f, 0.012f, 0.05f}, Shade(top, 1.05f),
                 {-15, s * 25, 0});
        break;
    case Top::Polo:
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, spine, {s * 0.036f, 0.425f, -0.05f}, {0.045f, 0.012f, 0.05f}, Shade(top, 1.25f),
                 {-15, s * 25, 0});
        Part(r, Shape::Sphere, spine, {0, 0.37f, -0.092f}, {0.012f, 0.045f, 0.004f}, Shade(top, 1.3f));
        Part(r, Shape::Sphere, spine, {-0.07f, 0.3f, -0.103f}, {0.011f, 0.014f, 0.004f}, {235, 235, 235, 255});
        Part(r, Shape::Sphere, spine, {0.075f, 0.3f, -0.103f}, {0.022f, 0.018f, 0.004f}, {40, 150, 70, 255});
        break;
    case Top::Blazer:
        Part(r, Shape::Sphere, spine, {0, 0.32f, -0.09f}, {0.045f, 0.12f, 0.022f}, L.trim);              // shirt
        Part(r, Shape::Sphere, spine, {0, 0.29f, -0.108f}, {0.013f, 0.11f, 0.004f}, {120, 30, 40, 255}); // tie
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, spine, {s * 0.058f, 0.32f, -0.097f}, {0.022f, 0.12f, 0.012f}, Shade(top, 0.88f),
                 {0, 0, s * 14});
        Part(r, Shape::Sphere, spine, {0, 0.13f, -0.098f}, {0.008f, 0.008f, 0.004f}, {40, 30, 20, 255});
        break;
    }
}

// ---------------------------------------------------------------------- head
void HumanoidBody::DrawHead(Renderer& r, const Matrix& h, const Pose& p) const
{
    const Appearance& L = look_;
    const Color skin = L.skin;
    const Color skinDark = Shade(skin, 0.9f);

    Part(r, Shape::Sphere, h, {0, 0.12f, 0.005f}, {0.1f, 0.123f, 0.11f}, skin);               // skull
    Part(r, Shape::Sphere, h, {0, 0.065f, -0.018f}, {0.083f, 0.075f, 0.088f}, L.stubble ? Shade(skin, 0.86f) : skin);
    if (L.faceless) {   // smooth, featureless face
        DrawHair(r, h);
        return;
    }
    for (float s : {-1.0f, 1.0f}) {
        Part(r, Shape::Sphere, h, {s * 0.099f, 0.115f, 0.0f}, {0.015f, 0.03f, 0.02f}, skinDark);   // ears
        Part(r, Shape::Sphere, h, {s * 0.036f, 0.134f, -0.094f}, {0.018f, 0.011f, 0.008f}, {240, 236, 230, 255});
        Part(r, Shape::Sphere, h, {s * 0.036f, 0.134f, -0.1f}, {0.0085f, 0.0085f, 0.004f}, {40, 28, 22, 255});
        const float lift = p.browRaise * 0.011f;
        Part(r, Shape::Sphere, h, {s * 0.037f, 0.161f + lift, -0.1f}, {0.02f, 0.005f, 0.006f}, Shade(L.hairColor, 0.8f),
             {0, 0, s * (-6.0f - p.browRaise * 9.0f)});
    }
    Part(r, Shape::Sphere, h, {0, 0.108f, -0.108f}, {0.016f, 0.026f, 0.022f}, skinDark);       // nose

    const Color lips{120, 62, 58, 255};
    const Color mouthCol = p.mouthOpen > 0.2f ? Color{70, 30, 30, 255} : lips;
    const Vector3 mouthSize{0.019f + p.smile * 0.006f, 0.004f + p.mouthOpen * 0.011f, 0.006f};

    if (L.beard) {
        Part(r, Shape::Sphere, h, {0, 0.05f, -0.022f}, {0.09f, 0.07f, 0.082f}, L.hairColor);
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, h, {s * 0.082f, 0.09f, -0.008f}, {0.014f, 0.045f, 0.035f}, L.hairColor);
        Part(r, Shape::Sphere, h, {0, 0.064f, -0.102f}, mouthSize, mouthCol);
    } else {
        Part(r, Shape::Sphere, h, {0, 0.064f, -0.098f}, mouthSize, mouthCol);
    }
    if (L.moustache || L.beard) {
        Part(r, Shape::Sphere, h, {0, 0.081f, -0.102f}, {0.027f, 0.008f, 0.008f}, L.hairColor);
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
        Part(r, Shape::Sphere, h, {0, 0.13f, 0.04f}, {0.104f, 0.1f, 0.09f}, hc);
        const int rings = full ? 3 : 2;
        for (int ring = 0; ring < rings; ++ring) {
            const int count = 7 + ring * 4;
            const float elev = (70.0f - ring * 24.0f) * DEG2RAD;
            for (int i = 0; i < count; ++i) {
                const float az = (i * 360.0f / count + ring * 17.0f) * DEG2RAD;
                const float rr = full ? 0.112f : 0.104f;
                const Vector3 c{std::cos(az) * std::cos(elev) * rr, 0.155f + std::sin(elev) * rr * 0.8f,
                                std::sin(az) * std::cos(elev) * rr + 0.012f};
                if (c.z < -0.075f && c.y < 0.2f) continue;   // keep the forehead clear
                const float b = full ? 0.036f : 0.03f;
                Part(r, Shape::Sphere, h, c, {b, b * 0.9f, b}, Shade(hc, 0.92f + 0.16f * ((i + ring) % 2)));
            }
        }
        Part(r, Shape::Sphere, h, {0, 0.235f, 0.0f}, {0.06f, 0.035f, 0.06f}, hc);
        break;
    }
    case HairStyle::Cap:
        Part(r, Shape::Sphere, h, {0, 0.12f, 0.03f}, {0.104f, 0.095f, 0.095f}, hc);
        Part(r, Shape::Sphere, h, {0, 0.175f, 0.008f}, {0.112f, 0.08f, 0.12f}, L.capColor);
        Part(r, Shape::Sphere, h, {0, 0.18f, -0.118f}, {0.078f, 0.009f, 0.065f}, Shade(L.capColor, 0.9f), {-8, 0, 0});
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
// Every limb is a capsule: a cylinder with a sphere of the SAME radius at each
// joint, so segments stay connected and round whatever the angle.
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
    const float ru = 0.044f, rf = 0.037f;   // upper arm / forearm radius
    const Color upperCol = (L.sleeves == Sleeves::Short) ? L.skin : shirt;
    const Color foreCol = (L.sleeves == Sleeves::Long) ? shirt : L.skin;

    // Shoulder ball, upper arm, elbow ball.
    Part(r, Shape::Sphere, arm, {0, 0, 0}, {0.052f, 0.052f, 0.052f}, shirt, {}, cloth);
    Part(r, Shape::Cylinder, arm, {0, -UpperArm, 0}, {ru, UpperArm, ru}, upperCol,  {}, cloth);
    Part(r, Shape::Sphere, elbow, {0, 0, 0}, {0.041f, 0.041f, 0.041f}, L.sleeves == Sleeves::Short ? L.skin : shirt);
    if (L.sleeves == Sleeves::Short) {
        Part(r, Shape::Sphere, arm, {0, -0.075f, 0}, {0.056f, 0.1f, 0.056f}, shirt, {}, cloth);   // rounded sleeve
        if (L.top == Top::Jersey)
            Part(r, Shape::Sphere, arm, {0, -0.15f, 0}, {0.053f, 0.016f, 0.053f}, L.trim);
    }

    // Forearm and wrist.
    Part(r, Shape::Cylinder, elbow, {0, -Forearm, 0}, {rf, Forearm, rf}, foreCol, {}, cloth);
    Part(r, Shape::Sphere, hand, {0, 0, 0}, {0.034f, 0.034f, 0.034f}, foreCol);
    if (L.sleeves == Sleeves::Rolled)
        Part(r, Shape::Sphere, elbow, {0, -0.04f, 0}, {0.05f, 0.06f, 0.05f}, shirt, {}, cloth);
    if (L.sleeves == Sleeves::Long)
        Part(r, Shape::Sphere, elbow, {0, -Forearm + 0.012f, 0}, {0.041f, 0.018f, 0.041f}, L.trim);
    if (L.watchLeft && side == 0)
        Part(r, Shape::Sphere, elbow, {0, -Forearm + 0.025f, 0}, {0.041f, 0.014f, 0.041f}, L.watchColor);

    // Hand: palm, fingers and thumb, joined at the wrist ball.
    Part(r, Shape::Sphere, hand, {0, -0.045f, -0.004f}, {0.034f, 0.05f, 0.021f}, L.skin);
    Part(r, Shape::Sphere, hand, {0, -0.088f, -0.01f}, {0.03f, 0.03f, 0.017f}, L.skin, {-15, 0, 0});
    Part(r, Shape::Sphere, hand, {-s * 0.028f, -0.038f, -0.014f}, {0.012f, 0.028f, 0.012f}, L.skin, {0, 0, s * 25});
    DrawItem(r, hand, item);
}

void HumanoidBody::DrawItem(Renderer& r, const Matrix& hand, HeldItem item) const
{
    switch (item) {
    case HeldItem::None:
        break;
    case HeldItem::Marker:
        Part(r, Shape::Cylinder, hand, {0, -0.06f, -0.07f}, {0.011f, 0.13f, 0.011f}, {245, 245, 245, 255}, {90, 0, 0});
        Part(r, Shape::Cylinder, hand, {0, -0.06f, -0.2f}, {0.012f, 0.025f, 0.012f}, {30, 60, 170, 255}, {90, 0, 0});
        break;
    case HeldItem::Pen:
        Part(r, Shape::Cylinder, hand, {0, -0.07f, -0.06f}, {0.005f, 0.13f, 0.005f}, {30, 50, 140, 255}, {70, 0, 0});
        break;
    case HeldItem::TeaCup:
        Part(r, Shape::Cylinder, hand, {0, -0.1f, -0.045f}, {0.038f, 0.085f, 0.038f}, {246, 244, 238, 255});
        Part(r, Shape::Cylinder, hand, {0, -0.02f, -0.045f}, {0.034f, 0.004f, 0.034f}, {150, 98, 60, 255});
        break;
    }
}

// ---------------------------------------------------------------------- legs
void HumanoidBody::DrawLeg(Renderer& r, const Matrix& pelvis, const LegPose& g, int side) const
{
    const Appearance& L = look_;
    const float s = (side == 0) ? -1.0f : 1.0f;
    const Matrix thigh = Mul(Mul(Rx(g.hip), Mul(Rz(g.abduct * s), T(s * 0.085f, 0, 0))), pelvis);
    const Matrix knee = Mul(Mul(Rx(g.knee), T(0, -Thigh, 0)), thigh);
    const Surface cloth{&textures_.Fabric(), {2, 3}};
    const float rt = 0.072f, rs = 0.06f;

    Part(r, Shape::Sphere, thigh, {0, 0, 0}, {rt, rt, rt}, L.pants, {}, cloth);                     // hip ball
    Part(r, Shape::Cylinder, thigh, {0, -Thigh, 0}, {rt, Thigh, rt}, L.pants, {}, cloth);
    Part(r, Shape::Sphere, knee, {0, 0, 0}, {0.066f, 0.066f, 0.066f}, L.pants, {}, cloth);          // knee ball
    Part(r, Shape::Cylinder, knee, {0, -Shin + 0.05f, 0}, {rs, Shin - 0.05f, rs}, L.pants, {}, cloth);
    Part(r, Shape::Sphere, knee, {0, -Shin + 0.05f, 0}, {rs, 0.03f, rs}, L.pants, {}, cloth);        // hem
    if (L.cargoPockets)
        Part(r, Shape::Sphere, thigh, {s * 0.066f, -0.27f, 0.0f}, {0.014f, 0.07f, 0.055f}, Shade(L.pants, 1.15f));

    // Shoe: rounded upper + toe + a flat lighter sole.
    const float y = -Shin + 0.04f;
    Part(r, Shape::Sphere, knee, {0, y, -0.035f}, {0.052f, 0.042f, 0.1f}, L.shoes);
    Part(r, Shape::Sphere, knee, {0, y - 0.008f, -0.11f}, {0.048f, 0.032f, 0.065f}, L.shoes);
    Part(r, Shape::Sphere, knee, {0, -Shin + 0.008f, -0.06f}, {0.054f, 0.01f, 0.13f}, L.soles);
}
