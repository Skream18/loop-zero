// The bus stand and car parks at sunset: a big gravel yard with the white
// COMSATS buses (blue stripes, destination boards, route cards) lined up
// side by side and a yellow bus at the far end; motorcycle rows; two long
// car-park sheds with curved green posts; the large grey office block, the
// pink three-storey building, the white building with the Pakistani and
// Turkish flags and the Department of Chemistry; the road out towards the
// main gate with a pickup truck on it.
#include "areas/Area.h"

#include "raymath.h"

namespace {
const Environment kSunset{{-0.8f, 0.18f, -0.55f}, {2.4f, 1.6f, 1.0f}, {0.42f, 0.46f, 0.60f}, {0.30f, 0.24f, 0.18f},
                          {0.86f, 0.74f, 0.64f}, 0.000018f, 0.0f};
const Color kCarColours[] = {{240, 240, 238, 255}, {205, 205, 210, 255}, {150, 140, 120, 255}, {30, 30, 34, 255},
                             {240, 240, 238, 255}, {180, 30, 36, 255},  {120, 124, 130, 255}, {240, 240, 238, 255}};
} // namespace

BusStand::BusStand(AreaTextures& t) : Area(t)
{
    t.Sign("COMSATS", {200, 210, 216, 255}, {40, 80, 140, 255}, 512, 96);
    t.Sign("COMSATS  Islamabad", {236, 236, 230, 255}, {150, 120, 70, 255}, 512, 96);
    t.Sign("DEPARTMENT OF CHEMISTRY", {236, 230, 216, 255}, {60, 60, 70, 255}, 768, 96);
    t.Sign("PAK-TURK MAARIF", {236, 236, 232, 255}, {40, 60, 120, 255});
    t.Flag(false);
    t.Flag(true);
}

Environment BusStand::Light() const { return kSunset; }

std::vector<BoundingBox> BusStand::Colliders() const
{
    std::vector<BoundingBox> out;
    for (int i = 0; i < 6; ++i) {
        const float z = -14.0f + i * 4.2f;
        out.push_back({{-5.5f, 0, z - 1.3f}, {5.5f, 3.3f, z + 1.3f}});
    }
    return out;
}

void BusStand::Draw(AreaKit& k) const
{
    const AreaTextures& T = k.T();
    const Texture2D& dest = T.Sign("COMSATS", {200, 210, 216, 255}, {40, 80, 140, 255}, 512, 96);
    const Texture2D& side = T.Sign("COMSATS  Islamabad", {236, 236, 230, 255}, {150, 120, 70, 255}, 512, 96);

    // ---- ground: gravel yard, concrete roads, grass beyond
    k.Ground({0, 0, 0}, {320, 280}, {176, 160, 120, 255}, &T.DryGrass(), {40, 36});
    k.Ground({0, 0.02f, 0}, {110, 70}, {190, 182, 172, 255}, &T.Gravel(), {14, 9});
    k.Ground({0, 0.03f, 42}, {150, 9}, {196, 192, 186, 255}, &T.Concrete(), {20, 1});     // road to the main gate
    k.Ground({-62, 0.03f, 0}, {9, 110}, {196, 192, 186, 255}, &T.Concrete(), {1, 14});     // road past the car park
    k.Curb({-75, 0, 37.4f}, {75, 0, 37.4f});
    k.Curb({-75, 0, 46.6f}, {75, 0, 46.6f});

    // ---- the buses: six white COMSATS buses side by side, fronts facing +X
    for (int i = 0; i < 6; ++i) k.Bus({0, 0, -14.0f + i * 4.2f}, 0, false, &dest, &side);
    k.Bus({-34, 0, -22}, 20, true, nullptr, nullptr);     // the yellow bus at the far end
    k.Bus({-30, 0, -10}, -10, false, &dest, &side);       // one more pulling in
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
    for (int i = 0; i < 13; ++i) {
        k.Car({-53.0f, 0, -36.0f + i * 5.2f}, 0, kCarColours[i % 8]);
        if (i % 4 != 2) k.Car({-47.0f, 0, -34.0f + i * 5.2f}, 180, kCarColours[(i + 3) % 8]);
    }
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
    k.Pickup({18, 0, 42}, 0, {230, 230, 226, 255});
    k.Car({-10, 0, 44}, 180, {200, 200, 205, 255});
    k.Mast({30, 0, -30}, 24.0f);
    for (int i = 0; i < 6; ++i) k.StreetLamp({-60.0f + i * 24.0f, 0, 36.6f}, 90);
    for (int i = 0; i < 12; ++i) k.Tree({-70.0f + i * 12.0f, 0, 52.0f + (i % 2) * 3}, 7.5f + (i % 3), 5.0f, 120 + i, i % 4 == 1);
    for (int i = 0; i < 4; ++i) k.Tree({40.0f + (i % 2) * 6, 0, -8.0f + i * 7}, 8.0f, 5.5f, 140 + i, true);
    k.Person({-14, 0, 6}, 60, {120, 30, 40, 255}, {236, 236, 232, 255});
    k.Person({-12, 0, -2}, 100, {30, 30, 34, 255}, {30, 30, 34, 255});
    k.Person({10, 0, 14}, 200, {236, 236, 232, 255}, {236, 236, 232, 255});
    k.Person({12, 0, -20}, 270, {40, 60, 90, 255}, {30, 30, 40, 255});
}
