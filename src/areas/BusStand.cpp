// The bus stand and car parks at sunset: a big gravel yard with the white
// COMSATS buses (blue stripes, destination boards, route cards) lined up
// side by side and a yellow bus at the far end; motorcycle rows; two long
// car-park sheds with curved green posts; the large grey office block, the
// pink three-storey building, the white building with the Pakistani and
// Turkish flags and the Department of Chemistry; the road out towards the
// main gate with a pickup truck on it.
#include "areas/Area.h"

#include "core/Transform.h"
#include "raymath.h"

#include <cmath>

namespace {
const Environment kSunset{{-0.8f, 0.18f, -0.55f}, {2.4f, 1.6f, 1.0f}, {0.42f, 0.46f, 0.60f}, {0.30f, 0.24f, 0.18f},
                          {0.86f, 0.74f, 0.64f}, 0.000018f, 0.0f};
const BoundingBox kRepairBay{{28, 0, 18}, {42, 3, 25}};
const float kBenchZ[] = {-8.0f, -3.0f, 2.0f};
const Color kCarColours[] = {{240, 240, 238, 255}, {205, 205, 210, 255}, {150, 140, 120, 255}, {30, 30, 34, 255},
                             {240, 240, 238, 255}, {180, 30, 36, 255},  {120, 124, 130, 255}, {240, 240, 238, 255}};
} // namespace

BusStand::BusStand(AreaTextures& t) : Area(t)
{
    t.Sign("COMSATS", {200, 210, 216, 255}, {40, 80, 140, 255}, 512, 96);
    t.Sign("COMSATS  Islamabad", {236, 236, 230, 255}, {150, 120, 70, 255}, 512, 96);
    t.Sign("DEPARTMENT OF CHEMISTRY", {236, 230, 216, 255}, {60, 60, 70, 255}, 768, 96);
    t.Sign("PAK-TURK MAARIF", {236, 236, 232, 255}, {40, 60, 120, 255});
    t.Sign("REPAIR BAY", {30, 34, 44, 255}, {250, 200, 60, 255}, 512, 96);
    t.Flag(false);
    t.Flag(true);
}

Environment BusStand::Light() const { return kSunset; }

std::vector<BoundingBox> BusStand::FixedColliders() const
{
    std::vector<BoundingBox> out;
    out.push_back({{51, 0, -57}, {65, 11, -23}});                 // Pak-Turk building
    out.push_back({{52, 0, -1}, {68, 14, 29}});                   // Chemistry
    out.push_back({{63.6f, 0, 36.6f}, {64.6f, 1.3f, 37.4f}});     // the barrier's post
    out.push_back({{29.5f, 0, -30.5f}, {30.5f, 20, -29.5f}});     // floodlight mast
    for (float x : {-56.0f, -44.0f})                              // the sheds' posts
        for (int i = 0; i <= 10; ++i) out.push_back({{x - 0.12f, 0, -40.0f + i * 7.0f - 0.12f}, {x + 0.12f, 2.6f, -40.0f + i * 7.0f + 0.12f}});
    return out;
}

std::vector<BoundingBox> BusStand::Colliders() const
{
    std::vector<BoundingBox> out = FixedColliders();
    if (gate_ < 0.7f) out.push_back({{63.9f, 0, 37.4f}, {64.3f, 1.2f, 46.6f}});   // the barrier is down
    return out;
}

void BusStand::Update(float dt)
{
    Area::Update(dt);
    gate_ += Clamp((gateOpen_ ? 1.0f : 0.0f) - gate_, -dt * 0.9f, dt * 0.9f);
}

std::vector<AreaAction> BusStand::Actions() const
{
    return {{0, {64.1f, 0, 36.0f}, 2.2f, gateOpen_ ? "Close the gate" : "Open the gate"}};
}

ActionResult BusStand::Use(int)
{
    gateOpen_ = !gateOpen_;
    return {ActionResult::DoorMoved, "", 0, {}, 0};
}

std::vector<VehicleSpot> BusStand::Vehicles() const
{
    std::vector<VehicleSpot> v;
    for (int i = 0; i < 6; ++i) v.push_back({VehicleKind::Bus, {0, 0, -14.0f + i * 4.2f}, 0, {236, 236, 230, 255}});
    v.push_back({VehicleKind::YellowBus, {-34, 0, -22}, 20, {226, 180, 40, 255}});
    v.push_back({VehicleKind::Bus, {-30, 0, -10}, -10, {236, 236, 230, 255}});
    const VehicleKind kinds[3] = {VehicleKind::Sedan, VehicleKind::Hatchback, VehicleKind::Sedan};
    for (int i = 0; i < 13; ++i) {
        v.push_back({i == 5 ? VehicleKind::Pickup : kinds[i % 3], {-53.0f, 0, -36.0f + i * 5.2f}, 0, kCarColours[i % 8]});
        if (i % 4 != 2) v.push_back({kinds[(i + 1) % 3], {-47.0f, 0, -34.0f + i * 5.2f}, 180, kCarColours[(i + 3) % 8]});
    }
    v.push_back({VehicleKind::Pickup, {18, 0, 42}, 0, {60, 90, 70, 255}});
    v.push_back({VehicleKind::Hatchback, {-10, 0, 44}, 180, {200, 170, 60, 255}});
    return v;
}

std::vector<ParkingBay> BusStand::ParkingBays() const
{
    std::vector<ParkingBay> b;
    for (int i = 0; i < 6; ++i) b.push_back({{0, 0, -14.0f + i * 4.2f}, 0, {12.0f, 3.6f}});
    for (int i = 0; i < 13; ++i) {
        b.push_back({{-53.0f, 0, -36.0f + i * 5.2f}, 0, {5.6f, 2.8f}});
        b.push_back({{-47.0f, 0, -34.0f + i * 5.2f}, 180, {5.6f, 2.8f}});
    }
    return b;
}

bool BusStand::RepairBay(BoundingBox& where) const
{
    where = kRepairBay;
    return true;
}

std::vector<NpcSpot> BusStand::NpcSpots() const
{
    return {{NpcSpot::Wait, {14.6f, 0, -10.2f}, 90}, {NpcSpot::Wait, {14.6f, 0, -5.4f}, 90}, {NpcSpot::Wait, {14.6f, 0, -0.6f}, 90},
            {NpcSpot::Wait, {14.6f, 0, 4.4f}, 90},   {NpcSpot::Wait, {13.6f, 0, 5.4f}, 90},  {NpcSpot::Door, {51.2f, 0, 14}, 90},
            {NpcSpot::Door, {50.2f, 0, -40}, 90},    {NpcSpot::Stand, {22, 0, 12}, 120},     {NpcSpot::Stand, {24, 0, -12}, 180},
            {NpcSpot::Stand, {10, 0, 20}, 0},        {NpcSpot::Stand, {20, 0, 33}, 0}};
}

void BusStand::Draw(AreaKit& k) const
{
    const AreaTextures& T = k.T();

    // ---- ground: gravel yard, concrete roads, grass beyond
    k.Ground({0, 0, 0}, {320, 280}, {176, 160, 120, 255}, &T.DryGrass(), {40, 36});
    k.Ground({0, 0.02f, 0}, {110, 70}, {190, 182, 172, 255}, &T.Gravel(), {14, 9});
    k.Ground({0, 0.03f, 42}, {150, 9}, {196, 192, 186, 255}, &T.Concrete(), {20, 1});     // road to the main gate
    k.Ground({-62, 0.03f, 0}, {9, 110}, {196, 192, 186, 255}, &T.Concrete(), {1, 14});     // road past the car park
    k.Curb({-75, 0, 37.4f}, {75, 0, 37.4f});
    k.Curb({-75, 0, 46.6f}, {75, 0, 46.6f});

    // ---- parking spaces, painted on the ground (the vehicles are real objects, see Vehicles())
    for (const ParkingBay& p : ParkingBays())
        for (float e : {-0.5f, 0.5f}) k.Box({p.pos.x, 0.045f, p.pos.z + e * p.size.y}, {p.size.x, 0.012f, 0.1f}, {244, 244, 238, 255});
    // ---- the repair bay: drive in and have everything fixed
    const Vector3 rc{(kRepairBay.min.x + kRepairBay.max.x) / 2, 0, (kRepairBay.min.z + kRepairBay.max.z) / 2};
    k.Ground({rc.x, 0.035f, rc.z}, {14, 7}, {150, 156, 164, 255}, &T.Concrete(), {4, 2});
    for (float e : {-3.5f, 3.5f}) k.Box({rc.x, 0.05f, rc.z + e}, {14, 0.014f, 0.16f}, {250, 190, 40, 255});
    for (float x : {28.4f, 41.6f}) k.Pole({x, 0, 25.5f}, 0.09f, 3.6f, {70, 80, 96, 255});
    k.Box({rc.x, 3.6f, 25.0f}, {14, 0.12f, 1.8f}, {180, 60, 50, 255});
    k.Sign({rc.x, 3.0f, 25.4f}, {5.0f, 0.8f}, 180, T.Sign("REPAIR BAY", {30, 34, 44, 255}, {250, 200, 60, 255}, 512, 96));
    k.Box({29.6f, 0.5f, 26.2f}, {1.4f, 1.0f, 0.6f}, {190, 50, 44, 255});     // tool chest
    for (int i = 0; i < 3; ++i) k.Pole({40.6f, i * 0.26f, 26.4f}, 0.4f, 0.24f, {28, 28, 30, 255});   // spare tyres
    // ---- the barrier on the road to the main gate
    k.Box({64.1f, 0.6f, 37.0f}, {0.5f, 1.2f, 0.5f}, {220, 170, 40, 255});
    for (int i = 0; i < 9; ++i) {
        const float a = gate_ * 82.0f * DEG2RAD, d = 0.5f + i * 1.05f;
        const Matrix m = MatrixMultiply(xf::Compose({0, 0, 0}, {0.1f, 0.14f, 1.05f}, {-gate_ * 82.0f, 0, 0}),
                                        MatrixTranslate(64.1f, 1.1f + std::sin(a) * d, 37.0f + std::cos(a) * d));
        k.R().Draw(Shape::Cube, m, i % 2 ? Color{236, 236, 232, 255} : Color{200, 40, 40, 255});
    }
    k.Box({8.5f, 0.25f, 9.5f}, {0.4f, 0.5f, 0.3f}, {120, 200, 220, 255});   // a shopping bag left on the ground

    // ---- motorcycles in two rows near the yard
    const Color bikeColours[] = {{180, 30, 30, 255}, {30, 30, 34, 255}, {30, 60, 140, 255}, {180, 30, 30, 255}};
    for (int row = 0; row < 2; ++row)
        for (int i = 0; i < 12; ++i)
            k.Motorbike({26.0f + i * 1.1f, 0, -18.0f + row * 3.2f}, 90, bikeColours[(i + row) % 4]);

    // ---- car park: two long sheds with cars under them
    const Color green{110, 150, 70, 255}, roof{60, 70, 66, 255};
    k.Canopy({-56, 0, -40}, {-56, 0, 30}, 6.0f, green, roof);
    k.Canopy({-44, 0, 30}, {-44, 0, -40}, 6.0f, green, roof);
    k.Hedge({-50, 0, 34}, {14, 0.8f, 1.4f});

    // ---- buildings around the yard
    k.Building({-30, 0, -68}, {44, 26, 18}, 0,
               T.Facade(AreaTextures::FacadeStyle::Grid, {214, 214, 210, 255}, {90, 110, 130, 255}), 14, 7,
               {190, 190, 188, 255});
    k.Building({16, 0, -62}, {38, 12, 14}, 0,
               T.Facade(AreaTextures::FacadeStyle::Grid, {222, 190, 170, 255}, {50, 120, 90, 255}), 11, 3,
               {200, 176, 160, 255});
    k.Building({58, 0, -40}, {34, 11, 14}, -90,
               T.Facade(AreaTextures::FacadeStyle::Strip, {236, 236, 232, 255}, {110, 170, 200, 255}), 9, 3,
               {226, 226, 222, 255});
    k.Sign({50.9f, 9.2f, -40}, {12, 2.0f}, -90, T.Sign("PAK-TURK MAARIF", {236, 236, 232, 255}, {40, 60, 120, 255}));
    k.Sign({50.9f, 9.2f, -48}, {3, 2}, -90, T.Flag(false));
    k.Sign({50.9f, 9.2f, -32}, {3, 2}, -90, T.Flag(true));
    k.Building({60, 0, 14}, {30, 14, 16}, -90,
               T.Facade(AreaTextures::FacadeStyle::Strip, {232, 222, 200, 255}, {70, 110, 120, 255}), 8, 4,
               {210, 200, 180, 255});
    k.Sign({51.9f, 3.6f, 14}, {9, 1.0f}, -90, T.Sign("DEPARTMENT OF CHEMISTRY", {236, 230, 216, 255}, {60, 60, 70, 255}, 768, 96));

    // ---- road traffic, lights, trees and people
    k.Mast({30, 0, -30}, 24.0f);
    for (float z : kBenchZ) k.ParkBench({16, 0, z}, 90);          // waiting for the bus
    for (int i = 0; i < 6; ++i) k.StreetLamp({-60.0f + i * 24.0f, 0, 36.6f}, 90);
    for (int i = 0; i < 12; ++i) k.Tree({-70.0f + i * 12.0f, 0, 52.0f + (i % 2) * 3}, 7.5f + (i % 3), 5.0f, 120 + i, i % 4 == 1);
    for (int i = 0; i < 4; ++i) k.Tree({40.0f + (i % 2) * 6, 0, -8.0f + i * 7}, 8.0f, 5.5f, 140 + i, true);
}

// ------------------------------------------------------------ roaming data
std::vector<PointLight> BusStand::Lamps() const
{
    std::vector<PointLight> l{{{30, 24.5f, -30}, {2.8f, 2.7f, 2.4f}, 75.0f}};
    for (int i = 0; i < 6; ++i) l.push_back({{-60.0f + i * 24.0f, 5.8f, 35.4f}, {2.4f, 1.9f, 1.2f}, 18.0f});
    return l;
}
std::vector<SitSpot> BusStand::SitSpots() const
{
    std::vector<SitSpot> s;
    for (float z : kBenchZ) s.push_back({{16, 0, z}, 90});
    return s;
}
std::vector<MapShape> BusStand::MapShapes() const
{
    const Color road{176, 174, 170, 255}, shed{92, 120, 80, 255};
    std::vector<MapShape> m{{{0, 0}, {110, 70}, {158, 148, 136, 255}}, {{0, 42}, {150, 9}, road}, {{-62, 0}, {9, 110}, road},
                            {{-53.3f, -5}, {6, 70}, shed}, {{-46.7f, -5}, {6, 70}, shed},
                            {{58, -40}, {14, 34}, {226, 226, 222, 255}}, {{60, 14}, {16, 30}, {224, 212, 188, 255}},
                            {{35, 21.5f}, {14, 7}, {200, 160, 80, 255}}};
    return m;
}
std::vector<MapPoi> BusStand::MapPois() const
{
    const Color c{255, 214, 90, 255};
    return {{{0, -3}, "Bus stand", c}, {{-50, -5}, "Car park", c}, {{32, -17}, "Motorbikes", c}, {{70, 42}, "Main gate", c}, {{35, 21.5f}, "Repair bay", {240, 120, 90, 255}}};
}
std::vector<PickupZone> BusStand::PickupZones() const
{
    return {{{8, -30}, {40, 32}, 18, 5}, {{-26, -30}, {-8, 32}, 10, 2}};
}
