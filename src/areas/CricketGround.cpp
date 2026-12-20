// The sunken cricket ground: a bowl of dry winter grass with a worn dirt
// outfield, boundary rope, pitch with white covers, sight screen and
// floodlight masts, ringed by a tall rubble-stone retaining wall. Buildings
// and trees sit on the higher ground around it, and the access road with
// blue/white kerbs and a "10" speed sign comes down at the south-west corner.
#include "areas/Area.h"

#include "raymath.h"

#include <cmath>

namespace {
constexpr float HalfX = 62.0f, HalfZ = 50.0f, WallH = 6.5f;
const Environment kMorning{{-0.55f, 0.42f, -0.7f}, {1.7f, 1.45f, 1.1f}, {0.46f, 0.52f, 0.64f}, {0.30f, 0.26f, 0.20f},
                           {0.62f, 0.70f, 0.80f}, 0.000012f, 0.0f};
} // namespace

CricketGround::CricketGround(AreaTextures& t) : Area(t)
{
    t.Sign("TO THE SPORTS GROUND", {30, 60, 120, 255}, {255, 255, 255, 255}, 512, 128);
    // Textures that draw text must be made before the first frame.
    t.Flag(false);
    t.Flag(true);
    t.SpeedSign();
    t.Sign("PAK-TURK MAARIF", {236, 236, 232, 255}, {40, 60, 120, 255});
}

Environment CricketGround::Light() const { return kMorning; }

void CricketGround::Draw(AreaKit& k) const
{
    const AreaTextures& T = k.T();

    // ---- the bowl floor: dirt outfield, then the oval of grass inside the rope
    k.Ground({0, 0, 0}, {HalfX * 2, HalfZ * 2}, {200, 175, 150, 255}, &T.Dirt(), {14, 12});
    k.Disc({0, 0.01f, 0}, 47.0f, 39.0f, {196, 186, 150, 255}, &T.DryGrass(), {10, 9});
    k.Disc({0, 0.015f, 0}, 30.0f, 24.0f, {214, 198, 150, 255}, &T.DryGrass(), {8, 7});   // the sunlit infield
    // Boundary rope: a dark line running round the oval.
    for (int i = 0; i < 96; ++i) {
        const float a0 = 2 * PI * i / 96, a1 = 2 * PI * (i + 1) / 96;
        const Vector3 p0{std::cos(a0) * 48.0f, 0.05f, std::sin(a0) * 40.0f}, p1{std::cos(a1) * 48.0f, 0.05f, std::sin(a1) * 40.0f};
        const Vector3 mid = Vector3Lerp(p0, p1, 0.5f);
        k.Box(mid, {Vector3Distance(p0, p1) + 0.05f, 0.06f, 0.06f}, {30, 28, 26, 255}, nullptr, {1, 1},
              std::atan2(-(p1.z - p0.z), p1.x - p0.x) * RAD2DEG);
    }
    // Pitch: 22 yards of rolled clay with white creases, half under a white cover.
    k.Ground({0, 0.03f, -2}, {3.2f, 22.0f}, {196, 170, 120, 255}, &T.Dirt(), {1, 6});
    for (float z : {-9.8f, 5.8f}) k.Box({0, 0.04f, z}, {3.0f, 0.01f, 0.06f}, {245, 245, 240, 255});
    k.Box({-38.0f, 0.06f, -20.0f}, {5.0f, 0.04f, 9.0f}, {232, 234, 236, 255});   // the cover, rolled off to the side
    k.Box({-38.6f, 0.2f, -20.0f}, {0.6f, 0.3f, 0.6f}, {200, 160, 40, 255});   // the kit bag
    for (float z : {-9.8f, 5.8f})   // popping creases, and the return creases beside them
        for (float x : {-1.35f, 1.35f}) k.Box({x, 0.04f, z + (z < 0 ? -0.6f : 0.6f)}, {0.05f, 0.01f, 1.2f}, {245, 245, 240, 255});
    k.Sign({-4.0f, 2.1f, 44.0f}, {3.4f, 1.0f}, 180, T.Sign("TO THE SPORTS GROUND", {30, 60, 120, 255}, {255, 255, 255, 255}, 512, 128));
    for (float x : {-5.6f, -2.4f}) k.Pole({x, 0, 44.05f}, 0.05f, 2.6f, {90, 96, 104, 255});
    for (float z : {-11.0f, 7.0f})
        for (int s = -1; s <= 1; ++s) k.Pole({s * 0.11f, 0, z}, 0.02f, 0.71f, {236, 220, 190, 255});   // stumps
    // Sight screen at the far end.
    const Color frame{70, 74, 78, 255};
    k.Box({-2, 2.2f, -46.0f}, {9.0f, 3.6f, 0.08f}, {238, 238, 236, 255});
    for (float x : {-6.5f, 2.5f}) k.Box({x, 2.2f, -46.1f}, {0.12f, 4.4f, 0.12f}, frame);

    // ---- retaining wall of rubble stone all round, with a railing on top
    const Color stone{150, 146, 140, 255};
    k.Box({0, WallH / 2, -HalfZ - 0.5f}, {HalfX * 2 + 2, WallH, 1}, stone, &T.Stone(), {HalfX * 2 / 3, WallH / 3});
    k.Box({0, WallH / 2, HalfZ + 0.5f}, {HalfX * 2 + 2, WallH, 1}, stone, &T.Stone(), {HalfX * 2 / 3, WallH / 3});
    k.Box({-HalfX - 0.5f, WallH / 2, 0}, {1, WallH, HalfZ * 2}, stone, &T.Stone(), {HalfZ * 2 / 3, WallH / 3});
    k.Box({HalfX + 0.5f, WallH / 2, 0}, {1, WallH, HalfZ * 2}, stone, &T.Stone(), {HalfZ * 2 / 3, WallH / 3});
    for (int i = -20; i <= 20; ++i) {
        k.Pole({i * 3.0f, WallH, -HalfZ - 0.6f}, 0.03f, 1.0f, {200, 200, 196, 255});
        k.Pole({i * 3.0f, WallH, HalfZ + 0.6f}, 0.03f, 1.0f, {200, 200, 196, 255});
    }
    k.Box({0, WallH + 1.0f, -HalfZ - 0.6f}, {HalfX * 2, 0.05f, 0.05f}, {200, 200, 196, 255});
    k.Box({0, WallH + 1.0f, HalfZ + 0.6f}, {HalfX * 2, 0.05f, 0.05f}, {200, 200, 196, 255});
    // Bushes growing out of the wall.
    for (int i = 0; i < 18; ++i) {
        const float x = -HalfX + 6 + i * 7.0f;
        k.Ball({x, 1.0f + (i % 3) * 1.2f, -HalfZ + 0.3f}, {1.6f, 1.2f, 0.8f}, {64, 84, 50, 255}, &T.Leaves());
    }

    // ---- floodlight masts at the corners of the field
    for (Vector3 m : {Vector3{-56, 0, -44}, Vector3{56, 0, -44}, Vector3{-56, 0, 44}, Vector3{56, 0, 44}}) k.Mast(m, 26.0f);

    for (float x : {-14.0f, 14.0f}) k.ParkBench({x, 0, 43}, 0);   // for spectators

    // ---- the plateau around the bowl
    const float top = WallH;
    const Color grass{180, 170, 130, 255};
    k.Ground({0, top, -HalfZ - 40}, {300, 78}, grass, &T.DryGrass(), {40, 10});
    k.Ground({0, top, HalfZ + 40}, {300, 78}, grass, &T.DryGrass(), {40, 10});
    k.Ground({-HalfX - 60, top, 0}, {118, HalfZ * 2 + 2}, grass, &T.DryGrass(), {16, 12});
    k.Ground({HalfX + 60, top, 0}, {118, HalfZ * 2 + 2}, grass, &T.DryGrass(), {16, 12});

    // North: the white Pak-Turk building with its flags, and the hostel blocks.
    k.Building({-34, top, -78}, {42, 12, 16}, 0, T.Facade(AreaTextures::FacadeStyle::Grid, {238, 238, 236, 255}, {110, 170, 200, 255}),
               12, 3, {220, 220, 218, 255});
    k.Building({-6, top, -82}, {10, 16, 10}, 0, T.Facade(AreaTextures::FacadeStyle::Grid, {238, 238, 236, 255}, {110, 170, 200, 255}),
               3, 4, {220, 220, 218, 255});
    k.Sign({-34, top + 10.2f, -69.9f}, {14, 2.2f}, 0, T.Sign("PAK-TURK MAARIF", {236, 236, 232, 255}, {40, 60, 120, 255}));
    k.Sign({-44, top + 10.2f, -69.9f}, {3, 2}, 0, T.Flag(false));
    k.Sign({-24, top + 10.2f, -69.9f}, {3, 2}, 0, T.Flag(true));
    k.Building({44, top, -76}, {14, 18, 12}, 0, T.Facade(AreaTextures::FacadeStyle::Residential, {214, 200, 172, 255}, {70, 90, 100, 255}),
               4, 6, {190, 180, 160, 255});
    k.Building({60, top, -70}, {12, 22, 14}, 0, T.Facade(AreaTextures::FacadeStyle::Residential, {222, 210, 186, 255}, {70, 90, 100, 255}),
               3, 7, {190, 180, 160, 255});
    k.Box({44, top + 19.0f, -76}, {6, 0.15f, 4}, {40, 50, 90, 255});   // solar panels on the roof

    // South-west: the unfinished concrete frame and the access road down into the ground.
    k.Skeleton({-40, top, 84}, 6, 3, 4, 0);
    k.Building({-8, top, 90}, {16, 20, 12}, 0, T.Facade(AreaTextures::FacadeStyle::Residential, {226, 214, 192, 255}, {80, 100, 110, 255}),
               5, 6, {200, 190, 170, 255});
    // Concrete road running along the south rim, with blue/white kerbs.
    k.Ground({-20, top + 0.02f, HalfZ + 8}, {90, 7}, {196, 192, 186, 255}, &T.Concrete(), {14, 1});
    k.Curb({-65, top, HalfZ + 4.4f}, {25, top, HalfZ + 4.4f});
    k.Curb({-65, top, HalfZ + 11.6f}, {25, top, HalfZ + 11.6f});
    // Speed sign, bin and benches by the road.
    k.Pole({-30, top, HalfZ + 3.5f}, 0.04f, 2.0f, {120, 120, 125, 255});
    k.Sign({-30, top + 2.2f, HalfZ + 3.48f}, {0.8f, 0.8f}, 180, T.SpeedSign());
    k.Bin({-27, top, HalfZ + 3.0f});
    k.Bench({-20, top, HalfZ + 2.0f}, 0, {220, 190, 40, 255});

    // Trees all round the rim (some bare in the winter sun).
    for (int i = 0; i < 28; ++i) {
        const float side = static_cast<float>(i % 4);
        Vector3 p;
        const float t = static_cast<float>(i / 4) / 7.0f;
        if (side == 0) p = {-HalfX + t * HalfX * 2, top, -HalfZ - 6};
        else if (side == 1) p = {-HalfX + t * HalfX * 2, top, HalfZ + 18};
        else if (side == 2) p = {-HalfX - 6, top, -HalfZ + t * HalfZ * 2};
        else p = {HalfX + 6, top, -HalfZ + t * HalfZ * 2};
        k.Tree(p, 7.0f + (i % 3) * 1.5f, 5.0f, i, i % 5 == 0);
    }
}

// ------------------------------------------------------------ roaming data
std::vector<PointLight> CricketGround::Lamps() const
{
    std::vector<PointLight> l;
    for (float x : {-56.0f, 56.0f})
        for (float z : {-44.0f, 44.0f}) l.push_back({{x, 26.5f, z}, {3.2f, 3.1f, 2.8f}, 95.0f});
    return l;
}
std::vector<SitSpot> CricketGround::SitSpots() const { return {{{-14, 0, 43}, 0}, {{14, 0, 43}, 0}}; }
std::vector<MapShape> CricketGround::MapShapes() const
{
    return {{{0, 0}, {124, 100}, {158, 124, 92, 255}},
            {{0, 0}, {94, 78}, {150, 150, 84, 255}, true},
            {{0, -2}, {4, 22}, {222, 196, 146, 255}},
            {{-2, -46}, {9, 1.5f}, {240, 240, 240, 255}}};
}
std::vector<MapPoi> CricketGround::MapPois() const { return {{{0, -2}, "Cricket pitch", {255, 214, 90, 255}}}; }
std::vector<PickupZone> CricketGround::PickupZones() const
{
    return {{{-30, 24}, {30, 42}, 14, 4}, {{-58, -46}, {58, -38}, 8, 0}, {{-58, -30}, {-50, 30}, 6, 1}};
}

std::vector<AreaAction> CricketGround::Actions() const
{
    return {{0, {-2.5f, 0, 9}, 7.0f, "Play cricket"}, {1, {-4, 0, 43.4f}, 2.4f, "Go to the sports ground"}};
}
ActionResult CricketGround::Use(int id)
{
    if (id == 0) return {ActionResult::Sport, "", 0, {}, 0};
    return {ActionResult::Travel, "", 1, {-1.5f, 0, 14.5f}, 0};
}
