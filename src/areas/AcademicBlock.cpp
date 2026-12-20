// Outside Academic Block III: the beige five-storey block with vertical fins,
// green glass and a metal roof overhang; AC units stacked by the wall; the
// tall blue directory sign and the COMSATS board in a grass strip edged with
// blue/white kerbs; the stamped-paver plaza with long wooden benches and
// terracotta pots; and the concrete road with trees and a UBL sign.
#include "areas/Area.h"

#include "raymath.h"

namespace {
const Environment kOvercast{{-0.4f, 0.75f, 0.55f}, {1.1f, 1.02f, 0.92f}, {0.60f, 0.62f, 0.68f}, {0.34f, 0.30f, 0.25f},
                            {0.76f, 0.77f, 0.80f}, 0.00002f, 0.0f};
const float kPlazaLamps[] = {-10.0f, 8.0f, 26.0f};
const Color kBeige{226, 196, 166, 255};
constexpr float RoofY = 22.13f;   // top of the metal roof
constexpr float BuildingZ = -14.0f, Depth = 16.0f, Height = 21.0f, Width = 64.0f;
} // namespace

AcademicBlock::AcademicBlock(AreaTextures& t) : Area(t)
{
    t.BlockDirectory();
    t.Sign("COMSATS University Islamabad", {50, 34, 76, 255}, {226, 226, 232, 255}, 640, 96);
    t.Sign("WORLD UNIVERSITY RANKINGS", {60, 130, 200, 255}, {255, 255, 255, 255}, 512, 96);
    t.Sign("UBL", {30, 110, 190, 255}, {255, 255, 255, 255}, 192, 128);
}

Environment AcademicBlock::Light() const { return kOvercast; }

std::vector<BoundingBox> AcademicBlock::Colliders() const
{
    const float back = BuildingZ - Depth / 2, front = BuildingZ + Depth / 2;
    return {{{-Width / 2, 0, back}, {Width / 2, RoofY, front + 0.6f}},
            {{-22.5f, 0, 9.4f}, {-19.5f, 4, 10.6f}},   // the sign
            // Railings round the roof, and the stair room on it.
            {{-Width / 2, RoofY, front + 0.1f}, {Width / 2, RoofY + 1.1f, front + 0.3f}},
            {{-Width / 2, RoofY, back}, {Width / 2, RoofY + 1.1f, back + 0.2f}},
            {{-Width / 2, RoofY, back}, {-Width / 2 + 0.2f, RoofY + 1.1f, front}},
            {{Width / 2 - 0.2f, RoofY, back}, {Width / 2, RoofY + 1.1f, front}},
            {{16.7f, RoofY, -19.0f}, {21.7f, RoofY + 2.6f, -13.6f}}};
}

void AcademicBlock::Draw(AreaKit& k) const
{
    const AreaTextures& T = k.T();
    const float front = BuildingZ + Depth / 2;

    // ---- ground: road, grass strip, paver plaza
    k.Ground({0, 0, 20}, {140, 80}, {210, 200, 170, 255}, &T.DryGrass(), {24, 14});
    k.Ground({-40, 0.02f, 20}, {12, 80}, {200, 196, 190, 255}, &T.Concrete(), {2, 14});              // road
    k.Ground({8, 0.03f, front + 9}, {58, 18}, WHITE, &T.Pavers(), {14, 5});                           // plaza
    k.Ground({-20, 0.03f, front + 9}, {14, 18}, {120, 150, 80, 255}, &T.Grass(), {3, 4});            // grass strip
    k.Curb({-33.8f, 0, -6}, {-33.8f, 0, 50});
    k.Curb({-27, 0, front + 0.5f}, {-27, 0, front + 18});
    k.Curb({-13, 0, front + 0.5f}, {-13, 0, front + 18});
    k.Hedge({-20, 0, front + 1.6f}, {13, 1.4f, 1.6f});
    k.Box({-20, 0.35f, front + 3.2f}, {12, 0.5f, 0.6f}, {160, 150, 140, 255}, &T.Stone(), {6, 1});   // low brick edge

    // ---- the building
    const Texture2D& facade = T.Facade(AreaTextures::FacadeStyle::Tall, kBeige, {46, 110, 96, 255});
    k.Building({0, 0, BuildingZ}, {Width, Height, Depth}, 0, facade, 16, 5, {196, 170, 144, 255});
    // Vertical fins and full-height green glass strips.
    for (int i = 0; i <= 8; ++i) {
        const float x = -Width / 2 + i * (Width / 8);
        k.Box({x, Height / 2, front + 0.5f}, {1.4f, Height + 0.6f, 1.0f}, {222, 190, 160, 255});
        if (i < 8 && i % 2 == 0)
            k.Box({x + Width / 16, Height / 2 - 1, front + 0.15f}, {1.2f, Height - 3, 0.1f}, {34, 92, 76, 255});
    }
    // Metal roof overhang sweeping out over the top.
    k.Box({0, Height + 1.0f, BuildingZ + 1.5f}, {Width + 3, 0.25f, Depth + 6}, {150, 156, 160, 255}, &T.Roof(), {16, 4});
    for (int i = 0; i <= 10; ++i)
        k.Box({-Width / 2 + i * (Width / 10), Height + 0.5f, front + 2.5f}, {0.15f, 1.0f, 0.15f}, {140, 144, 148, 255});
    // The roof you can walk on: railings, the stair room, water tanks and AC units.
    const float back = BuildingZ - Depth / 2;
    for (float z : {back + 0.1f, front + 0.2f}) {
        k.Box({0, RoofY + 1.05f, z}, {Width, 0.07f, 0.07f}, {90, 96, 104, 255});
        k.Box({0, RoofY + 0.55f, z}, {Width, 0.05f, 0.05f}, {90, 96, 104, 255});
        for (int i = 0; i <= 16; ++i) k.Box({-Width / 2 + i * 4.0f, RoofY + 0.53f, z}, {0.07f, 1.06f, 0.07f}, {90, 96, 104, 255});
    }
    for (float x : {-Width / 2 + 0.1f, Width / 2 - 0.1f}) k.Box({x, RoofY + 1.05f, BuildingZ}, {0.07f, 0.07f, Depth}, {90, 96, 104, 255});
    k.Box({19.2f, RoofY + 1.3f, -16.3f}, {5.0f, 2.6f, 5.4f}, {226, 206, 180, 255}, &T.Concrete(), {2, 1});
    k.Box({19.2f, RoofY + 2.65f, -16.3f}, {5.4f, 0.12f, 5.8f}, {150, 130, 110, 255});
    k.Box({19.2f, RoofY + 1.05f, -13.58f}, {1.1f, 2.1f, 0.06f}, {130, 60, 50, 255});
    for (float x : {-20.0f, -16.5f, 4.0f}) {
        k.Pole({x, RoofY, -17}, 1.1f, 1.7f, {70, 110, 160, 255});
        k.Pole({x, RoofY + 1.7f, -17}, 0.5f, 0.2f, {60, 96, 140, 255});
    }
    for (int i = 0; i < 4; ++i) k.AcUnit({-8.0f + i * 1.6f, RoofY, -18.0f}, 0);
    // Directory banner on the wall and an entrance with a yellow railing.
    k.Sign({-14, 9.0f, front + 1.02f}, {4.0f, 0.9f}, 0, T.Sign("WORLD UNIVERSITY RANKINGS", {60, 130, 200, 255}, {255, 255, 255, 255}, 512, 96));
    k.Box({-14, 6.0f, front + 1.01f}, {4.0f, 5.0f, 0.04f}, {70, 140, 210, 255});
    k.Box({-24, 1.5f, front + 0.2f}, {4, 3.0f, 0.1f}, {50, 60, 66, 255});                           // doorway
    k.Box({-24, 0.25f, front + 1.2f}, {6, 0.5f, 2.0f}, {200, 196, 190, 255}, &T.Concrete(), {2, 1}); // steps
    for (float x : {-27.0f, -21.0f}) k.Box({x, 1.0f, front + 1.4f}, {0.06f, 1.0f, 1.8f}, {220, 180, 40, 255});
    // AC outdoor units stacked against the wall, with drain pipes.
    for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 2; ++j) k.AcUnit({2.0f + i * 1.0f, j * 0.7f, front + 0.4f}, 0);
    for (float x : {12.0f, 24.0f}) k.Pole({x, 0, front + 0.1f}, 0.08f, Height, {200, 200, 196, 255});

    // ---- the signs in the grass strip
    k.Box({-21, 1.05f, front + 10}, {0.15f, 2.1f, 0.15f}, {60, 50, 40, 255});
    k.Box({-19, 1.05f, front + 10}, {0.15f, 2.1f, 0.15f}, {60, 50, 40, 255});
    k.Sign({-20, 3.4f, front + 10.1f}, {2.6f, 4.4f}, 0, T.BlockDirectory());
    k.Box({-20, 3.4f, front + 10.0f}, {2.8f, 4.6f, 0.1f}, {40, 60, 150, 255});
    k.Sign({-20, 0.9f, front + 10.12f}, {2.8f, 0.9f}, 0, T.Sign("COMSATS University Islamabad", {50, 34, 76, 255}, {226, 226, 232, 255}, 640, 96));
    k.Bin({-24, 0, front + 13});

    // ---- plaza: long benches and terracotta pots along the building
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 3; ++j) k.ParkBench({6.0f + j * 6.0f, 0.03f, front + 5.0f + i * 2.2f}, 0, 4.0f);
    for (int i = 0; i < 12; ++i) k.Pot({-8.0f + i * 3.2f, 0.03f, front + 2.2f});

    // ---- along the road: trees, the UBL sign, a lamp mast, people, a parked car
    for (int i = 0; i < 9; ++i) k.Tree({-47, 0, -4.0f + i * 6.5f}, 7.0f + (i % 3), 4.8f, 80 + i);
    k.Pole({-34, 0, 34}, 0.06f, 3.0f, {120, 120, 124, 255});
    k.Sign({-34, 3.4f, 34.05f}, {1.2f, 0.8f}, 0, T.Sign("UBL", {30, 110, 190, 255}, {255, 255, 255, 255}, 192, 128));
    k.Mast({-52, 0, 44}, 20.0f);
    for (float x : kPlazaLamps) k.StreetLamp({x, 0, 12.5f}, 0);
}

// ------------------------------------------------------------ roaming data
std::vector<PointLight> AcademicBlock::Lamps() const
{
    std::vector<PointLight> l{{{-52, 20.5f, 44}, {2.6f, 2.5f, 2.2f}, 55.0f}};
    for (float x : kPlazaLamps) l.push_back({{x + 1.2f, 5.8f, 12.5f}, {2.4f, 1.9f, 1.2f}, 18.0f});
    return l;
}
std::vector<SitSpot> AcademicBlock::SitSpots() const
{
    std::vector<SitSpot> s;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 3; ++j) s.push_back({{6.0f + j * 6.0f, 0.03f, -1.0f + i * 2.2f}, 180});
    return s;
}
std::vector<MapShape> AcademicBlock::MapShapes() const
{
    return {{{-40, 20}, {12, 80}, {170, 168, 164, 255}}, {{8, 3}, {58, 18}, {196, 176, 172, 255}},
            {{-20, 3}, {14, 18}, {110, 150, 74, 255}}, {{0, BuildingZ}, {Width, Depth}, kBeige}};
}
std::vector<MapPoi> AcademicBlock::MapPois() const
{
    const Color c{255, 214, 90, 255};
    return {{{-24, -5}, "Block III", c}, {{12, 3}, "Plaza", c}};
}
std::vector<PickupZone> AcademicBlock::PickupZones() const
{
    return {{{-33, 12}, {-14, 28}, 10, 2}, {{-12, 14}, {50, 44}, 12, 3}, {{-58, -4}, {-47, 46}, 6, 0}};
}

std::vector<VehicleSpot> AcademicBlock::Vehicles() const
{
    return {{VehicleKind::Sedan, {-38, 0, 42}, 90, {240, 240, 238, 255}}, {VehicleKind::Hatchback, {-38, 0, 33}, 90, {176, 40, 44, 255}}};
}
std::vector<NpcSpot> AcademicBlock::NpcSpots() const
{
    return {{NpcSpot::Door, {-24, 0, -4.4f}, 0},   {NpcSpot::Stand, {-4, 0, -2.5f}, 180}, {NpcSpot::Stand, {12, 0, 10}, 0},
            {NpcSpot::Stand, {26, 0, 9}, 45},      {NpcSpot::Stand, {-12, 0, 13}, 30},    {NpcSpot::Wait, {-31, 0, 24}, 90},
            {NpcSpot::Wait, {-31, 0, 26}, 90}};
}
std::vector<AreaAction> AcademicBlock::Actions() const
{
    return {{0, {-24, 0, -4.8f}, 1.9f, "Enter Academic Block III"}, {1, {19.2f, RoofY, -13.2f}, 1.9f, "Take the stairs down"}};
}
ActionResult AcademicBlock::Use(int id)
{
    if (id == 0) return {ActionResult::Travel, "", 5, {-24.6f, 0, 0}, 90};
    return {ActionResult::Travel, "", 5, {24.6f, 0, 0}, -90};
}
