// The basement corridors, following the annotated photos:
//   A (image 1): the hallway outside the classroom, doors on both sides,
//                high windows, metal benches, running away from the class.
//   B (image 2): at the end of A, a corridor to the left with a curved navy
//                wall on its right and glass notice boards on its left.
//   C (images 4 + 6): at the end of B a blue partition and a yellow door
//                ahead, and a left turn into a long hallway of doors.
// White walls, yellow doors, a suspended tile ceiling and terrazzo floors.
#include "areas/Area.h"

#include "core/Transform.h"
#include "raymath.h"

#include <cmath>

namespace {
constexpr float H = 2.9f;          // ceiling height
constexpr float T = 0.2f;          // wall thickness
const Color kWall{236, 236, 230, 255};
const Color kNavy{34, 52, 120, 255};
const Color kDoor{214, 186, 110, 255};
const Color kFrame{200, 172, 100, 255};
const Color kSkirt{200, 196, 190, 255};

struct Seg { Vector3 a; Vector3 b; };   // a wall from a to b (in XZ)

// Every wall of the three corridors.
const Seg kWalls[] = {
    {{-1.6f, 0, 6}, {-1.6f, 0, -30}},     // A west
    {{1.6f, 0, 6}, {1.6f, 0, -33}},       // A east
    {{-1.6f, 0, 6}, {1.6f, 0, 6}},        // A end (the classroom door)
    {{-26, 0, -30}, {-1.6f, 0, -30}},     // B north
    {{-29, 0, -33}, {1.6f, 0, -33}},      // B south
    {{-26, 0, -30}, {-26, 0, 6}},         // C east
    {{-29, 0, -33}, {-29, 0, 6}},         // C west
    {{-29, 0, 6}, {-26, 0, 6}},           // C end
};

BoundingBox WallBox(const Seg& s)
{
    return {{std::min(s.a.x, s.b.x) - T / 2, 0, std::min(s.a.z, s.b.z) - T / 2},
            {std::max(s.a.x, s.b.x) + T / 2, H, std::max(s.a.z, s.b.z) + T / 2}};
}

// A yellow door with frame, glass slit and transom, set into a wall.
// pos = centre of the door on the wall surface, yaw = direction the door faces.
void Door(AreaKit& k, Vector3 pos, float yaw)
{
    const Matrix f = xf::Pose(pos, yaw);
    auto box = [&](Vector3 c, Vector3 s, Color col) { k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose(c, s), f), col); };
    box({0, 1.05f, 0.02f}, {0.95f, 2.1f, 0.05f}, kDoor);
    box({-0.5f, 1.2f, 0.04f}, {0.08f, 2.4f, 0.08f}, kFrame);
    box({0.5f, 1.2f, 0.04f}, {0.08f, 2.4f, 0.08f}, kFrame);
    box({0, 2.38f, 0.04f}, {1.08f, 0.08f, 0.08f}, kFrame);
    box({0, 2.12f, 0.04f}, {1.0f, 0.06f, 0.08f}, kFrame);
    box({0, 2.25f, 0.035f}, {0.9f, 0.18f, 0.02f}, {60, 70, 76, 255});     // transom glass
    box({-0.2f, 1.35f, 0.05f}, {0.1f, 0.7f, 0.01f}, {170, 190, 196, 255}); // slit window
    box({0.36f, 1.0f, 0.07f}, {0.12f, 0.03f, 0.04f}, {190, 190, 194, 255}); // handle
    box({-0.85f, 1.7f, 0.03f}, {0.16f, 0.1f, 0.02f}, {200, 50, 60, 255});   // room number plate
}

// High clerestory window strip (the rooms' windows onto the corridor).
void HighWindow(AreaKit& k, Vector3 pos, float yaw, float width)
{
    const Matrix f = xf::Pose(pos, yaw);
    k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({0, 0, 0.02f}, {width, 0.55f, 0.06f}), f), {120, 124, 120, 255});
    k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({0, 0, 0.04f}, {width - 0.1f, 0.45f, 0.02f}), f), {50, 66, 70, 255});
    k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({0, 0, 0.05f}, {0.04f, 0.45f, 0.02f}), f), {120, 124, 120, 255});
}

// A row of three linked steel airport-style seats.
void SteelSeats(AreaKit& k, Vector3 pos, float yaw)
{
    const Matrix f = xf::Pose(pos, yaw);
    const Color steel{170, 172, 176, 255};
    for (int i = 0; i < 3; ++i) {
        k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({-0.6f + i * 0.6f, 0.45f, 0}, {0.52f, 0.04f, 0.46f}), f), steel);
        k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({-0.6f + i * 0.6f, 0.72f, -0.22f}, {0.52f, 0.5f, 0.04f}, {-12, 0, 0}), f), steel);
    }
    k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({0, 0.3f, -0.05f}, {1.9f, 0.05f, 0.08f}), f), steel);
    for (float x : {-0.8f, 0.8f})
        k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose({x, 0.15f, -0.05f}, {0.05f, 0.3f, 0.5f}), f), steel);
}
} // namespace

Basement::Basement(AreaTextures& t) : Area(t) {}

Environment Basement::Light() const
{
    // Indoors: no sun, cool fluorescent ambient, a little haze down long corridors.
    return {{0, 1, 0}, {0, 0, 0}, {0.20f, 0.21f, 0.22f}, {0.16f, 0.16f, 0.15f}, {0.10f, 0.10f, 0.10f}, 0.0009f, 0.0f};
}

std::vector<BoundingBox> Basement::Colliders() const
{
    std::vector<BoundingBox> out;
    for (const Seg& s : kWalls) out.push_back(WallBox(s));
    out.push_back({{-8, 0, -33}, {-2, H, -31.6f}});   // the curved navy wall bulges into B
    return out;
}

std::vector<PointLight> Basement::Lights() const
{
    std::vector<PointLight> l;
    const Vector3 c{0.95f, 1.0f, 1.05f};
    for (float z : {3.0f, -7.0f, -17.0f, -27.0f}) l.push_back({{0, H - 0.2f, z}, Vector3Scale(c, 1.6f)});
    for (float x : {-6.0f, -16.0f}) l.push_back({{x, H - 0.2f, -31.5f}, Vector3Scale(c, 1.5f)});
    for (float z : {-28.0f, -18.0f, -8.0f, 2.0f}) l.push_back({{-27.5f, H - 0.2f, z}, Vector3Scale(c, 1.4f)});
    return l;
}

void Basement::Draw(AreaKit& k) const
{
    const AreaTextures& Tx = k.T();
    const Texture2D& terrazzo = k.TB().Terrazzo();

    // Floors and ceilings of the three corridors.
    struct Span { Vector3 c; Vector2 size; };
    const Span spans[] = {{{0, 0, -13.5f}, {3.2f, 39.0f}}, {{-13.7f, 0, -31.5f}, {30.6f, 3.0f}}, {{-27.5f, 0, -13.5f}, {3.0f, 39.0f}}};
    for (const Span& s : spans) {
        k.Ground(s.c, s.size, {236, 232, 222, 255}, &terrazzo, {s.size.x / 1.2f, s.size.y / 1.2f});
        k.R().Draw(Shape::Quad, xf::Compose({s.c.x, H, s.c.z}, {s.size.x, s.size.y, 1}, {90, 0, 0}), WHITE,
                   Surface{&Tx.CeilingTile(), {s.size.x / 0.6f, s.size.y / 0.6f}});
    }
    // Walls with marble skirting.
    for (const Seg& s : kWalls) {
        const BoundingBox b = WallBox(s);
        const Vector3 c = Vector3Scale(Vector3Add(b.min, b.max), 0.5f), size = Vector3Subtract(b.max, b.min);
        k.Box(c, size, kWall, &k.TB().Plaster(), {std::max(size.x, size.z) / 2, 1.5f});
        k.Box({c.x, 0.06f, c.z}, {size.x + 0.04f, 0.12f, size.z + 0.04f}, kSkirt);
    }

    // Ceiling lights (glowing panels) and air vents.
    for (const PointLight& l : Lights()) {
        k.Glow({l.position.x, H - 0.01f, l.position.z}, {0.9f, 0.02f, 0.3f}, {255, 252, 244, 255}, 2.4f);
        k.Box({l.position.x, H - 0.01f, l.position.z + 2.4f}, {0.55f, 0.02f, 0.55f}, {200, 200, 198, 255});
    }

    // ---- corridor A: doors facing each other, high windows between them
    for (int i = 0; i < 6; ++i) {
        const float z = 2.0f - i * 5.5f;
        Door(k, {-1.6f + T / 2, 0, z}, 90);
        Door(k, {1.6f - T / 2, 0, z - 1.2f}, -90);
        HighWindow(k, {-1.6f + T / 2, 2.3f, z - 2.4f}, 90, 1.8f);
        HighWindow(k, {1.6f - T / 2, 2.3f, z - 3.6f}, -90, 1.8f);
    }
    Door(k, {0, 0, 6 - T / 2}, 180);                                  // the classroom you came out of
    SteelSeats(k, {-1.25f, 0, -18}, 90);
    SteelSeats(k, {1.25f, 0, -21}, -90);
    k.Ball({1.5f, 2.2f, 4.0f}, {0.08f, 0.08f, 0.05f}, {200, 40, 40, 255});        // fire alarm bell
    k.Box({1.48f, 1.4f, 4.0f}, {0.04f, 0.12f, 0.12f}, {200, 40, 40, 255});        // call point

    // ---- corridor B: curved navy wall on the right, notice boards on the left
    for (int i = 0; i < 14; ++i) {
        const float a0 = PI * i / 14, a1 = PI * (i + 1) / 14;
        const Vector3 p0{-5 - std::cos(a0) * 3.0f, 0, -33.0f + std::sin(a0) * 1.4f};
        const Vector3 p1{-5 - std::cos(a1) * 3.0f, 0, -33.0f + std::sin(a1) * 1.4f};
        const Vector3 m = Vector3Lerp(p0, p1, 0.5f);
        k.Box({m.x, H / 2, m.z}, {Vector3Distance(p0, p1) + 0.05f, H, 0.2f}, kNavy, nullptr, {1, 1},
              std::atan2(-(p1.z - p0.z), p1.x - p0.x) * RAD2DEG);
    }
    k.Box({-18, H / 2, -32.85f}, {16, H, 0.1f}, kNavy);                      // navy paint further along
    for (int i = 0; i < 3; ++i) {
        const float x = -8.0f - i * 5.0f;
        k.Box({x, 1.55f, -30.12f}, {2.6f, 1.3f, 0.06f}, {74, 50, 36, 255});   // wooden frame
        k.Box({x, 1.55f, -30.16f}, {2.45f, 1.15f, 0.02f}, {22, 26, 30, 255}); // dark glass
        k.Box({x - 0.7f, 1.8f, -30.18f}, {0.3f, 0.4f, 0.01f}, {236, 236, 230, 255});   // a notice behind it
    }
    k.Pole({-4.5f, 0, -30.25f}, 0.08f, 0.6f, {200, 30, 30, 255});            // fire extinguisher
    k.Ball({-4.5f, 0.65f, -30.25f}, {0.05f, 0.06f, 0.05f}, {30, 30, 30, 255});

    // ---- end of B: blue partition booth and the yellow door ahead
    k.Box({-23.5f, 1.15f, -32.2f}, {3.0f, 2.3f, 1.4f}, kNavy);
    k.Box({-22.6f, 2.45f, -32.4f}, {0.3f, 0.3f, 0.1f}, {230, 230, 226, 255}); // wall fan
    Door(k, {-29 + T / 2, 0, -31.5f}, 90);

    // ---- corridor C: the long hallway after the left turn
    for (int i = 0; i < 6; ++i) {
        const float z = -26.0f + i * 5.5f;
        Door(k, {-29 + T / 2, 0, z}, 90);
        Door(k, {-26 - T / 2, 0, z + 1.5f}, -90);
        HighWindow(k, {-29 + T / 2, 2.3f, z + 2.6f}, 90, 1.8f);
        HighWindow(k, {-26 - T / 2, 2.3f, z - 1.2f}, -90, 1.8f);
    }
    SteelSeats(k, {-26.35f, 0, -14}, -90);
    k.Pole({-26.4f, 0, -6}, 0.2f, 0.6f, {40, 80, 170, 255});                // blue bin
    k.Box({-28.95f, 1.6f, -21}, {0.02f, 0.5f, 0.35f}, {80, 40, 90, 255});    // "FUTSAL" poster
    k.Box({-28.95f, 1.4f, -10}, {0.02f, 0.3f, 0.5f}, {240, 236, 210, 255});  // notices
}

// ------------------------------------------------------------ roaming data
std::vector<PointLight> Basement::Lamps() const { return {}; }
std::vector<SitSpot> Basement::SitSpots() const
{
    return {{{-1.2f, 0, -18}, -90}, {{1.2f, 0, -21}, 90}, {{-26.4f, 0, -14}, 90}};
}
std::vector<MapShape> Basement::MapShapes() const
{
    const Color floor{226, 220, 204, 255}, navy{60, 84, 170, 255};
    return {{{0, -13.5f}, {3.2f, 39}, floor}, {{-13.7f, -31.5f}, {30.6f, 3}, floor}, {{-27.5f, -13.5f}, {3, 39}, floor},
            {{-5, -32.6f}, {6, 1}, navy}, {{-23.5f, -32.2f}, {3, 1.4f}, navy}};
}
std::vector<MapPoi> Basement::MapPois() const { return {{{0, 5}, "Classroom", {255, 214, 90, 255}}}; }
std::vector<PickupZone> Basement::PickupZones() const { return {}; }
