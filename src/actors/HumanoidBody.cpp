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

// Draw one of this body's own meshes in a joint's local space.
void Body(Renderer& r, const Mesh& m, const Matrix& frame, Vector3 c, Color col, Vector3 rot = {0, 0, 0},
          Vector3 scale = {1, 1, 1}, const Surface& sf = {})
{
    r.DrawMesh(m, Mul(xf::Compose(c, scale, rot), frame), col, sf);
}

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

HumanoidBody::HumanoidBody(const Appearance& look, const TextureBank& textures)
    : look_(look), mesh_(std::make_unique<BodyMeshes>(look)), textures_(textures) {}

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
    DrawTorso(r, f.pelvis, f.spine, hideHead);
    if (!hideHead) DrawHead(r, f.head, p);   // hidden when you look out through these eyes
    DrawArm(r, f.spine, p.arm[0], 0, leftHand, f.hand[0]);
    DrawArm(r, f.spine, p.arm[1], 1, rightHand, f.hand[1]);
    DrawLeg(r, f.pelvis, p.leg[0], 0);
    DrawLeg(r, f.pelvis, p.leg[1], 1);
    return f;
}

// --------------------------------------------------------------------- torso
// One smooth torso surface (no stacked blobs), hips underneath, clothes details on top.
void HumanoidBody::DrawTorso(Renderer& r, const Matrix& pelvis, const Matrix& spine, bool hideNeck) const
{
    const Appearance& L = look_;
    const BodyMeshes& M = *mesh_;
    const Surface cloth{&textures_.Fabric(), {3, 3}};
    const Color top = L.shirt;

    Body(r, M.hips, pelvis, {0, 0, 0}, L.pants, {}, {1, 1, 1}, cloth);
    if (L.belt) {
        Part(r, Shape::Sphere, pelvis, {0, 0.075f, 0.004f}, {0.152f, 0.022f, 0.106f}, L.beltColor);
        Part(r, Shape::Sphere, pelvis, {0, 0.075f, -0.101f}, {0.02f, 0.015f, 0.006f}, {196, 160, 70, 255});
    }
    Body(r, M.torso, spine, {0, 0, 0}, top, {}, {1, 1, 1}, cloth);
    if (!hideNeck) Body(r, M.neck, spine, {0, 0.56f, 0.008f}, L.skin);

    switch (L.top) {
    case Top::Jersey:
        // V-neck trim, collar band, the "10" on the back and chest, a crest.
        Body(r, M.collar, spine, {0, 0.455f, 0.008f}, L.trim, {}, {1.0f, 0.6f, 1.0f});
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, spine, {s * 0.026f, 0.425f, -0.083f}, {0.008f, 0.042f, 0.008f}, L.trim, {0, 0, s * -32});
        Part(r, Shape::Quad, spine, {0, 0.25f, 0.104f}, {0.16f, 0.16f, 1}, WHITE, {}, Surface{&textures_.Jersey10()});
        Part(r, Shape::Quad, spine, {0.07f, 0.29f, -0.116f}, {0.07f, 0.07f, 1}, WHITE, {0, 180, 0}, Surface{&textures_.Jersey10()});
        Part(r, Shape::Sphere, spine, {-0.07f, 0.30f, -0.113f}, {0.016f, 0.016f, 0.004f}, {235, 235, 235, 255});
        break;
    case Top::ButtonShirt:
        Body(r, M.collar, spine, {0, 0.45f, 0.008f}, Shade(top, 1.04f), {-8, 0, 0}, {1.05f, 1.1f, 1.08f});
        Part(r, Shape::Sphere, spine, {0, 0.22f, -0.108f}, {0.006f, 0.2f, 0.004f}, Shade(top, 0.86f));
        for (int i = 0; i < 4; ++i)
            Part(r, Shape::Sphere, spine, {0, 0.1f + i * 0.09f, -0.111f}, {0.005f, 0.005f, 0.003f}, {230, 230, 230, 255});
        Part(r, Shape::Sphere, spine, {-0.075f, 0.30f, -0.111f}, {0.03f, 0.03f, 0.003f}, Shade(top, 0.93f));   // pocket
        break;
    case Top::Polo:
        Body(r, M.collar, spine, {0, 0.45f, 0.008f}, Shade(top, 1.3f), {-10, 0, 0}, {1.08f, 1.2f, 1.1f});
        Part(r, Shape::Sphere, spine, {0, 0.39f, -0.092f}, {0.012f, 0.045f, 0.004f}, Shade(top, 1.35f));
        Part(r, Shape::Sphere, spine, {-0.075f, 0.31f, -0.112f}, {0.011f, 0.014f, 0.003f}, {235, 235, 235, 255});
        Part(r, Shape::Sphere, spine, {0.075f, 0.31f, -0.112f}, {0.022f, 0.018f, 0.003f}, {40, 150, 70, 255});
        break;
    case Top::Blazer:
        Body(r, M.collar, spine, {0, 0.45f, 0.008f}, L.trim, {-8, 0, 0}, {1.02f, 1.0f, 1.05f});
        Part(r, Shape::Sphere, spine, {0, 0.34f, -0.094f}, {0.045f, 0.11f, 0.02f}, L.trim);
        Part(r, Shape::Sphere, spine, {0, 0.30f, -0.111f}, {0.013f, 0.11f, 0.004f}, {120, 30, 40, 255});
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, spine, {s * 0.058f, 0.33f, -0.103f}, {0.022f, 0.12f, 0.01f}, Shade(top, 0.86f), {0, 0, s * 14});
        Part(r, Shape::Sphere, spine, {0, 0.14f, -0.104f}, {0.008f, 0.008f, 0.004f}, {40, 30, 20, 255});
        break;
    }
}

// ---------------------------------------------------------------------- head
void HumanoidBody::DrawHead(Renderer& r, const Matrix& h, const Pose& p) const
{
    const Appearance& L = look_;
    const BodyMeshes& M = *mesh_;
    const Color skin = L.skin;
    const Color skinDark = Shade(skin, 0.88f);

    Body(r, M.head, h, {0, 0, 0}, skin);
    for (float s : {-1.0f, 1.0f})
        Body(r, M.ear, h, {s * 0.094f, 0.128f, 0.004f}, skinDark, {0, s * 12.0f, 0});
    if (L.faceless) {   // smooth, featureless face
        DrawHair(r, h);
        return;
    }
    if (L.stubble) Body(r, M.beard, h, {0, 0, 0.0f}, Shade(skin, 0.8f), {}, {1.012f, 1.0f, 1.012f});

    for (float s : {-1.0f, 1.0f}) {
        const float x = s * 0.034f;
        // Eye: white, coloured iris, dark pupil, and an eyelid on top.
        Part(r, Shape::Sphere, h, {x, 0.138f, -0.094f}, {0.0145f, 0.0095f, 0.008f}, {244, 240, 234, 255});
        Part(r, Shape::Sphere, h, {x, 0.137f, -0.1015f}, {0.0068f, 0.0068f, 0.0025f}, {74, 50, 34, 255});
        Part(r, Shape::Sphere, h, {x, 0.137f, -0.1035f}, {0.0032f, 0.0032f, 0.0012f}, {12, 10, 10, 255});
        Part(r, Shape::Sphere, h, {x + 0.002f, 0.140f, -0.1045f}, {0.0013f, 0.0013f, 0.0008f}, {255, 255, 255, 255},
             {}, Surface{nullptr, {1, 1}, 1.0f, 1.4f});   // catch-light makes the eyes look alive
        Part(r, Shape::Sphere, h, {x, 0.1445f, -0.096f}, {0.0158f, 0.0062f, 0.0088f}, skinDark);   // upper eyelid
        // Eyebrows move with the expression.
        const float lift = p.browRaise * 0.009f;
        Part(r, Shape::Sphere, h, {x, 0.158f + lift, -0.1035f}, {0.019f, 0.0042f, 0.006f}, Shade(L.hairColor, 0.8f),
             {0, 0, s * (-7.0f - p.browRaise * 9.0f)});
    }
    // Nose: a tapered bridge leaning forward, with nostril wings.
    Body(r, M.nose, h, {0, 0.146f, -0.101f}, skin, {24, 0, 0});
    for (float s : {-1.0f, 1.0f})
        Part(r, Shape::Sphere, h, {s * 0.011f, 0.111f, -0.108f}, {0.008f, 0.0065f, 0.0075f}, skinDark);

    // Lips and mouth: open for talking, wider for a smile.
    if (L.beard) Body(r, M.beard, h, {0, 0, 0}, L.hairColor, {}, {1.03f, 1.0f, 1.04f});
    const Color lips{150, 82, 76, 255};
    const float open = p.mouthOpen;
    const float mz = L.beard ? -0.016f : 0.0f;   // sit the mouth on top of the beard
    if (open > 0.15f)
        Part(r, Shape::Sphere, h, {0, 0.080f - open * 0.004f, -0.1035f + mz}, {0.0135f, 0.002f + open * 0.009f, 0.004f}, {60, 26, 26, 255});
    Part(r, Shape::Sphere, h, {0, 0.084f + open * 0.002f, -0.1045f + mz}, {0.017f + p.smile * 0.004f, 0.0042f, 0.006f}, lips);
    Part(r, Shape::Sphere, h, {0, 0.075f - open * 0.009f, -0.1035f + mz}, {0.015f + p.smile * 0.003f, 0.0048f, 0.006f}, lips);
    if (p.smile > 0.2f)
        for (float s : {-1.0f, 1.0f})
            Part(r, Shape::Sphere, h, {s * (0.019f + p.smile * 0.003f), 0.083f, -0.101f}, {0.0035f, 0.003f, 0.004f}, skinDark);

    if (L.moustache || L.beard)
        Part(r, Shape::Sphere, h, {0, 0.093f, -0.107f + mz * 0.6f}, {0.024f, 0.0065f, 0.007f}, L.hairColor);
    if (L.glasses) {
        const Color rim{30, 30, 34, 255};
        for (float s : {-1.0f, 1.0f}) {
            const float x = s * 0.034f;
            Part(r, Shape::Cube, h, {x, 0.150f, -0.112f}, {0.034f, 0.003f, 0.003f}, rim);
            Part(r, Shape::Cube, h, {x, 0.126f, -0.112f}, {0.034f, 0.003f, 0.003f}, rim);
            Part(r, Shape::Cube, h, {x + s * 0.017f, 0.138f, -0.112f}, {0.003f, 0.026f, 0.003f}, rim);
            Part(r, Shape::Cube, h, {x - s * 0.017f, 0.138f, -0.112f}, {0.003f, 0.026f, 0.003f}, rim);
            Part(r, Shape::Cube, h, {s * 0.085f, 0.145f, -0.06f}, {0.003f, 0.003f, 0.1f}, rim);
        }
        Part(r, Shape::Cube, h, {0, 0.143f, -0.112f}, {0.014f, 0.003f, 0.003f}, rim);
    }
    DrawHair(r, h);
}

void HumanoidBody::DrawHair(Renderer& r, const Matrix& h) const
{
    const Appearance& L = look_;
    const BodyMeshes& M = *mesh_;
    const Color hc = L.hairColor;
    switch (L.hair) {
    case HairStyle::Curly:
    case HairStyle::CurlyFull: {
        Body(r, M.hairCap, h, {0, 0, 0}, hc);
        // Curls: small bumps over the crown, darker and lighter for texture.
        const bool full = (L.hair == HairStyle::CurlyFull);
        const int rings = full ? 3 : 2;
        for (int ring = 0; ring < rings; ++ring) {
            const int count = 8 + ring * 5;
            const float elev = (68.0f - ring * 20.0f) * DEG2RAD;
            for (int i = 0; i < count; ++i) {
                const float az = (i * 360.0f / count + ring * 13.0f) * DEG2RAD;
                const float rr = full ? 0.118f : 0.108f;
                const Vector3 c{std::cos(az) * std::cos(elev) * rr, 0.168f + std::sin(elev) * rr * 0.85f,
                                std::sin(az) * std::cos(elev) * rr * 1.08f + 0.01f};
                if (c.z < -0.08f && c.y < 0.205f) continue;   // keep the forehead clear
                const float b = full ? 0.03f : 0.024f;
                Part(r, Shape::Sphere, h, c, {b, b * 0.85f, b}, Shade(hc, 0.9f + 0.2f * ((i + ring) % 2)));
            }
        }
        break;
    }
    case HairStyle::Cap:
        Body(r, M.hairCap, h, {0, 0.0f, 0.004f}, hc, {}, {0.99f, 1.0f, 0.99f});
        Part(r, Shape::Sphere, h, {0, 0.19f, 0.006f}, {0.106f, 0.08f, 0.116f}, L.capColor);
        Part(r, Shape::Cylinder, h, {0, 0.16f, 0.006f}, {0.106f, 0.03f, 0.116f}, L.capColor);
        Part(r, Shape::Sphere, h, {0, 0.178f, -0.125f}, {0.078f, 0.008f, 0.062f}, Shade(L.capColor, 0.88f), {-10, 0, 0});
        Part(r, Shape::Sphere, h, {0, 0.268f, 0.006f}, {0.011f, 0.007f, 0.011f}, Shade(L.capColor, 0.8f));
        break;
    case HairStyle::Scarf:   // a dupatta over the hair, wrapped round the neck
        Body(r, M.hairCap, h, {0, -0.004f, 0.002f}, L.capColor, {}, {1.1f, 1.07f, 1.1f});
        Part(r, Shape::Sphere, h, {0, 0.1f, 0.045f}, {0.108f, 0.13f, 0.085f}, L.capColor);
        Part(r, Shape::Sphere, h, {0, 0.0f, 0.012f}, {0.092f, 0.052f, 0.086f}, Shade(L.capColor, 0.94f));
        Part(r, Shape::Sphere, h, {0.03f, -0.08f, -0.085f}, {0.075f, 0.09f, 0.03f}, Shade(L.capColor, 0.9f));
        break;
    case HairStyle::ShortGrey:
        Body(r, M.hairCap, h, {0, -0.005f, 0.004f}, hc);
        Part(r, Shape::Sphere, h, {0, 0.232f, 0.0f}, {0.07f, 0.03f, 0.08f}, Shade(L.skin, 0.95f));   // thinning on top
        break;
    }
}

// ---------------------------------------------------------------------- arms
void HumanoidBody::DrawArm(Renderer& r, const Matrix& spine, const ArmPose& a, int side, HeldItem item, Matrix& handOut) const
{
    const Appearance& L = look_;
    const BodyMeshes& M = *mesh_;
    const float s = (side == 0) ? -1.0f : 1.0f;
    const Matrix arm = Mul(Mul(Mul(Ry(a.twist * s), Rx(a.pitch)), Mul(Rz(a.abduct * s), T(s * 0.19f * L.shoulderWidth, 0.41f, 0))), spine);
    const Matrix elbow = Mul(Mul(Rx(a.elbow), T(0, -UpperArm, 0)), arm);
    const Matrix hand = Mul(T(0, -Forearm, 0), elbow);
    handOut = hand;

    const Surface cloth{&textures_.Fabric(), {2, 2}};
    const Color shirt = L.shirt;
    const bool shortSleeve = L.sleeves == Sleeves::Short;
    const bool longSleeve = L.sleeves == Sleeves::Long;

    Body(r, M.upperArm, arm, {0, 0, 0}, shortSleeve ? L.skin : shirt, {}, {1, 1, 1}, shortSleeve ? Surface{} : cloth);
    if (shortSleeve) {
        Body(r, M.sleeve, arm, {0, 0.01f, 0}, shirt, {}, {1, 1, 1}, cloth);
        if (L.top == Top::Jersey) Part(r, Shape::Cylinder, arm, {0, -0.14f, 0}, {0.054f, 0.016f, 0.054f}, L.trim);
    }
    Body(r, M.forearm, elbow, {0, 0, 0}, longSleeve ? shirt : L.skin, {}, {1, 1, 1}, longSleeve ? cloth : Surface{});
    if (L.sleeves == Sleeves::Rolled)
        Body(r, M.sleeve, elbow, {0, 0.03f, 0}, shirt, {}, {0.9f, 0.55f, 0.9f}, cloth);   // rolled-up cuff
    if (longSleeve) Part(r, Shape::Cylinder, elbow, {0, -Forearm + 0.004f, 0}, {0.035f, 0.022f, 0.035f}, L.trim);
    if (L.watchLeft && side == 0) {
        Part(r, Shape::Cylinder, elbow, {0, -Forearm + 0.022f, 0}, {0.034f, 0.016f, 0.034f}, L.watchColor);
        Part(r, Shape::Cylinder, elbow, {0, -Forearm + 0.022f, 0}, {0.016f, 0.02f, 0.035f}, {30, 30, 34, 255}, {0, 0, 90});
    }

    // Hand: palm, four fingers (curled more when holding something) and a thumb.
    Body(r, M.palm, hand, {0, 0, -0.004f}, L.skin);
    const float curl = item == HeldItem::None ? 22.0f : 75.0f;
    for (int i = 0; i < 4; ++i) {
        const float fx = (-0.023f + i * 0.0155f) * -s;
        const float len = (i == 1 || i == 2) ? 1.0f : 0.88f;
        Body(r, M.finger, hand, {fx, -0.082f, -0.004f}, L.skin, {curl, 0, 0}, {1, len, 1});
    }
    Body(r, M.thumb, hand, {-s * 0.03f, -0.022f, -0.014f}, L.skin, {35, 0, s * 38});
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
        Part(r, Shape::Cylinder, hand, {0, -0.075f, -0.06f}, {0.005f, 0.13f, 0.005f}, {30, 50, 140, 255}, {70, 0, 0});
        break;
    case HeldItem::TeaCup:
        Part(r, Shape::Cylinder, hand, {0, -0.105f, -0.05f}, {0.038f, 0.085f, 0.038f}, {246, 244, 238, 255});
        Part(r, Shape::Cylinder, hand, {0, -0.025f, -0.05f}, {0.034f, 0.004f, 0.034f}, {150, 98, 60, 255});
        break;
    }
}

// ---------------------------------------------------------------------- legs
void HumanoidBody::DrawLeg(Renderer& r, const Matrix& pelvis, const LegPose& g, int side) const
{
    const Appearance& L = look_;
    const BodyMeshes& M = *mesh_;
    const float s = (side == 0) ? -1.0f : 1.0f;
    const Matrix thigh = Mul(Mul(Rx(g.hip), Mul(Rz(g.abduct * s), T(s * 0.085f, 0, 0))), pelvis);
    const Matrix knee = Mul(Mul(Rx(g.knee), T(0, -Thigh, 0)), thigh);
    const Surface cloth{&textures_.Fabric(), {2, 3}};

    Body(r, M.thigh, thigh, {0, 0, 0}, L.pants, {}, {1, 1, 1}, cloth);
    Body(r, M.shin, knee, {0, 0, 0}, L.pants, {}, {1.08f, 1, 1.08f}, cloth);   // trousers hang a little loose
    if (L.cargoPockets)
        Part(r, Shape::Sphere, thigh, {s * 0.07f, -0.27f, 0.0f}, {0.013f, 0.07f, 0.055f}, Shade(L.pants, 1.15f));

    // Shoe pointing forward, with a flatter, lighter sole and a few laces.
    const float y = -Shin + 0.04f;
    Body(r, M.shoe, knee, {0, y, 0.0f}, L.shoes, {-90, 0, 0});
    Body(r, M.shoe, knee, {0, y - 0.028f, 0.0f}, L.soles, {-90, 0, 0}, {1.05f, 1.04f, 0.32f});
    if (L.top != Top::Blazer)
        for (int i = 0; i < 3; ++i)
            Part(r, Shape::Cube, knee, {0, y + 0.035f - i * 0.004f, -0.02f - i * 0.025f}, {0.035f, 0.003f, 0.006f},
                 Shade(L.soles, 0.92f));
}
