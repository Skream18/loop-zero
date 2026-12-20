// The sports complex: two concrete basketball courts edged with dry grass and
// stamped-paver paths, the cream and pink "SPORTS COMPLEX" building, the tall
// beige hostel block, the unfinished concrete frame behind, fenced futsal
// courts with a covered shed, glass-green badminton courts, green metal
// benches, hedges and a floodlight mast.
#include "areas/Area.h"

#include "raymath.h"
#include "sports/Football.h"
#include "sports/Volleyball.h"

#include <cmath>

namespace {
const Environment kOvercast{{0.3f, 0.8f, 0.5f}, {1.0f, 0.95f, 0.88f}, {0.62f, 0.64f, 0.70f}, {0.34f, 0.30f, 0.24f},
                            {0.74f, 0.76f, 0.80f}, 0.000025f, 0.0f};
const Color kCourt{196, 194, 188, 255};
const Color kLine{246, 246, 242, 255};
const Color kBenchGreen{110, 190, 60, 255};
const float kPathLamps[] = {-22.0f, 16.0f, 30.0f};

// Painted lines of one basketball court centred at c (length along X).
void CourtLines(AreaKit& k, Vector3 c)
{
    const float L = 28, W = 15, t = 0.06f, y = c.y + 0.012f;
    k.Box({c.x, y, c.z - W / 2}, {L, 0.005f, t}, kLine);
    k.Box({c.x, y, c.z + W / 2}, {L, 0.005f, t}, kLine);
    k.Box({c.x - L / 2, y, c.z}, {t, 0.005f, W}, kLine);
    k.Box({c.x + L / 2, y, c.z}, {t, 0.005f, W}, kLine);
    k.Box({c.x, y, c.z}, {t, 0.005f, W}, kLine);
    // Centre circle and three-point arcs drawn as short segments.
    for (int i = 0; i < 32; ++i) {
        const float a = 2 * PI * i / 32;
        k.Box({c.x + std::cos(a) * 1.8f, y, c.z + std::sin(a) * 1.8f}, {0.36f, 0.005f, t}, kLine, nullptr, {1, 1},
              -a * RAD2DEG + 90);
    }
    for (float s : {-1.0f, 1.0f})
        for (int i = 0; i <= 20; ++i) {
            const float a = -PI / 2 + PI * i / 20;
            k.Box({c.x + s * (L / 2 - 1.6f - std::cos(a) * 6.7f), y, c.z + std::sin(a) * 6.7f}, {1.05f, 0.005f, t}, kLine,
                  nullptr, {1, 1}, a * RAD2DEG * s);
        }
}

// A goal standing on its line. 'out' points away from the field (+1 / -1 along the axis).
void GoalFrame(AreaKit& k, Vector3 c, float half, float high, bool alongX, float out)
{
    const Color post{246, 246, 244, 255}, net{214, 218, 224, 255};
    auto at = [&](float side, float y, float back) { return alongX ? Vector3{c.x + back * out, y, c.z + side} : Vector3{c.x + side, y, c.z + back * out}; };
    auto size = [&](float side, float y, float back) { return alongX ? Vector3{back, y, side} : Vector3{side, y, back}; };
    for (float s : {-half, half}) {
        k.Box(at(s, high / 2, 0), size(0.1f, high, 0.1f), post);
        k.Box(at(s, 0.04f, 0.8f), size(0.05f, 0.05f, 1.6f), post);
    }
    k.Box(at(0, high, 0), size(half * 2 + 0.1f, 0.1f, 0.1f), post);
    const int n = static_cast<int>(half * 2 / 0.4f);
    for (int i = 0; i <= n; ++i) k.Box(at(-half + i * half * 2 / n, high / 2, 1.6f), size(0.018f, high, 0.018f), net);
    for (int i = 1; i <= 5; ++i) {
        k.Box(at(0, high * i / 5, 1.6f), size(half * 2, 0.018f, 0.018f), net);
        for (float s : {-half, half}) k.Box(at(s, high * i / 5, 0.8f), size(0.018f, 0.018f, 1.6f), net);
    }
    for (int i = 1; i < n; i += 2) k.Box(at(-half + i * half * 2 / n, high, 0.8f), size(0.018f, 0.018f, 1.6f), net);
}

void DrawPitches(AreaKit& k)
{
    const AreaTextures& T = k.T();
    const Color line{244, 246, 242, 255};
    // ---- football: green turf, lines, a low fence with an opening, two goals
    const Vector3 c = Football::Centre;
    const float L = Football::HalfL, W = Football::HalfW;
    for (int i = 0; i < 8; ++i)   // mown stripes
        k.Ground({c.x - L + (i + 0.5f) * L / 4, 0.02f, c.z}, {L / 4, W * 2}, i % 2 ? Color{104, 158, 84, 255} : Color{122, 176, 96, 255}, &T.Grass(), {2, 8});
    auto mark = [&](float x, float z, float sx, float sz) { k.Box({c.x + x, 0.035f, c.z + z}, {sx, 0.008f, sz}, line); };
    for (float s : {-1.0f, 1.0f}) {
        mark(0, s * (W - 0.1f), L * 2, 0.1f);
        mark(s * (L - 0.05f), 0, 0.1f, W * 2);
        mark(s * (L - 5.0f), 0, 0.1f, 10.0f);
        for (float e : {-5.0f, 5.0f}) mark(s * (L - 2.5f), e, 5.0f, 0.1f);
        GoalFrame(k, {c.x + s * L, 0, c.z}, Football::GoalHalf, Football::GoalHigh, true, s);
    }
    mark(0, 0, 0.1f, W * 2);
    for (int i = 0; i < 24; ++i) {
        const float a = i * 15.0f;
        k.Box({c.x + std::cos(a * DEG2RAD) * 3, 0.035f, c.z + std::sin(a * DEG2RAD) * 3}, {0.1f, 0.008f, 0.8f}, line, nullptr, {1, 1}, -a);
    }
    const Color boards[3] = {{30, 90, 160, 255}, {236, 236, 232, 255}, {20, 120, 76, 255}};
    auto board = [&](Vector3 at, Vector3 size, int n) { k.Box(at, size, boards[n % 3]); };
    for (int i = 0; i < 11; ++i) {
        const float x = c.x - L + 2 + i * 4.0f;
        board({x, 0.45f, c.z + W + 0.15f}, {3.95f, 0.9f, 0.1f}, i);
        if (i != 5) board({x, 0.45f, c.z - W - 0.15f}, {3.95f, 0.9f, 0.1f}, i + 1);   // the way in
    }
    for (float s : {-1.0f, 1.0f})
        for (float e : {-1.0f, 1.0f}) board({c.x + s * (L + 0.15f), 0.45f, c.z + e * (Football::GoalHalf + (W - Football::GoalHalf) / 2)}, {0.1f, 0.9f, W - Football::GoalHalf}, e > 0 ? 0 : 2);

    // ---- the penalty spot and its own goal
    const Vector3 g = Penalties::Goal;
    k.Ground({g.x, 0.02f, g.z - 7}, {15, 17}, {112, 168, 90, 255}, &T.Grass(), {4, 5});
    k.Box({g.x, 0.035f, g.z}, {14, 0.008f, 0.1f}, line);
    for (float s : {-5.5f, 5.5f}) k.Box({g.x + s, 0.035f, g.z - 6}, {0.1f, 0.008f, 12}, line);
    k.Box({g.x, 0.035f, g.z - 12}, {11, 0.008f, 0.1f}, line);
    k.Disc({g.x, 0.036f, g.z - Penalties::Spot}, 0.16f, 0.16f, line, nullptr, {1, 1});
    GoalFrame(k, g, Penalties::GoalHalf, Penalties::GoalHigh, false, 1.0f);

    // ---- volleyball: an orange and blue court with the net across it
    const Vector3 v = Volleyball::Centre;
    k.Ground({v.x, 0.02f, v.z}, {24, 13}, {60, 110, 150, 255}, &T.Concrete(), {5, 3});
    k.Ground({v.x, 0.03f, v.z}, {Volleyball::HalfL * 2, Volleyball::HalfW * 2}, {222, 140, 80, 255}, &T.Concrete(), {4, 2});
    for (float s : {-1.0f, 1.0f}) {
        k.Box({v.x, 0.04f, v.z + s * Volleyball::HalfW}, {Volleyball::HalfL * 2 + 0.08f, 0.008f, 0.08f}, line);
        k.Box({v.x + s * Volleyball::HalfL, 0.04f, v.z}, {0.08f, 0.008f, Volleyball::HalfW * 2}, line);
        k.Box({v.x + s * 3.0f, 0.04f, v.z}, {0.08f, 0.008f, Volleyball::HalfW * 2}, line);
        k.Pole({v.x, 0, v.z + s * (Volleyball::HalfW + 0.6f)}, 0.06f, 2.5f, {60, 70, 84, 255});
    }
    k.Box({v.x, 0.04f, v.z}, {0.08f, 0.008f, Volleyball::HalfW * 2}, line);
    const float net = Volleyball::HalfW * 2 + 1.2f;
    k.Box({v.x, Volleyball::NetHigh, v.z}, {0.04f, 0.08f, net}, {250, 250, 246, 255});
    for (int i = 1; i <= 5; ++i) k.Box({v.x, Volleyball::NetHigh - i * 0.19f, v.z}, {0.014f, 0.014f, net}, {40, 42, 50, 255});
    for (int i = 0; i <= 40; ++i) k.Box({v.x, Volleyball::NetHigh - 0.48f, v.z - net / 2 + i * net / 40}, {0.014f, 0.95f, 0.014f}, {40, 42, 50, 255});

    // ---- the sports board by the path, and benches to watch from
    k.Box({-1.5f, 1.55f, 12.0f}, {3.6f, 1.7f, 0.1f}, {24, 70, 60, 255});
    for (float x : {-3.2f, 0.2f}) k.Pole({x, 0, 12.0f}, 0.05f, 2.5f, {90, 96, 104, 255});
    k.Sign({-1.5f, 2.1f, 12.06f}, {3.2f, 0.5f}, 0, T.Sign("SPORTS BOARD", {24, 70, 60, 255}, {250, 226, 130, 255}, 512, 96));
    k.Sign({-1.5f, 1.5f, 12.06f}, {3.3f, 0.4f}, 0, T.Sign("CRICKET   FOOTBALL", {24, 70, 60, 255}, WHITE, 768, 96));
    k.Sign({-1.5f, 1.05f, 12.06f}, {3.3f, 0.4f}, 0, T.Sign("PENALTIES   VOLLEYBALL", {24, 70, 60, 255}, WHITE, 768, 96));
    k.Mast({30, 0, 46}, 20.0f);
    k.Mast({-26, 0, 60}, 20.0f);
}
} // namespace

SportsComplex::SportsComplex(AreaTextures& t) : Area(t)
{
    t.Sign("SPORTS COMPLEX", {232, 222, 196, 255}, {226, 140, 40, 255}, 768, 96);
    t.Sign("SPORTS BOARD", {24, 70, 60, 255}, {250, 226, 130, 255}, 512, 96);
    t.Sign("CRICKET   FOOTBALL", {24, 70, 60, 255}, WHITE, 768, 96);
    t.Sign("PENALTIES   VOLLEYBALL", {24, 70, 60, 255}, WHITE, 768, 96);
    t.Sign("SPORTS OFFICE", {40, 90, 160, 255}, {240, 240, 240, 255}, 256, 64);
    t.Sign("FITNESS CENTER", {40, 90, 160, 255}, {240, 240, 240, 255}, 256, 64);
}

Environment SportsComplex::Light() const { return kOvercast; }

std::vector<BoundingBox> SportsComplex::Colliders() const
{
    return {{{-14, 0, -28}, {14, 9, -18}},      // sports complex building
            {{20, 0, -30}, {44, 25, -14}},      // hostel block
            {{22, 0, 2}, {48, 4, 20}},          // futsal cage
            // The football fence (open in the middle of the near side) and the nets.
            {{-20, 0, 62.1f}, {24, 0.9f, 62.3f}}, {{-20, 0, 35.7f}, {0, 0.9f, 35.9f}}, {{4, 0, 35.7f}, {24, 0.9f, 35.9f}},
            {{-20.3f, 0, 36}, {-20.1f, 0.9f, 46.4f}}, {{-20.3f, 0, 51.6f}, {-20.1f, 0.9f, 62}},
            {{24.1f, 0, 36}, {24.3f, 0.9f, 46.4f}}, {{24.1f, 0, 51.6f}, {24.3f, 0.9f, 62}},
            {{-42.05f, 0, 37.9f}, {-41.95f, 2.3f, 48.1f}}, {{-3.3f, 0, 11.9f}, {0.3f, 2.4f, 12.1f}}};
}

void SportsComplex::Draw(AreaKit& k) const
{
    const AreaTextures& T = k.T();
    // Ground: winter lawns, the two courts on a raised concrete apron, paver paths.
    k.Ground({0, 0, 20}, {140, 134}, {210, 196, 160, 255}, &T.DryGrass(), {24, 22});
    DrawPitches(k);
    k.Box({-4, 0.05f, 2}, {32, 0.1f, 18}, kCourt, &T.Concrete(), {6, 4});
    CourtLines(k, {-4, 0.1f, 2});
    k.Box({-4, 0.05f, -12.5f}, {24, 0.1f, 9}, kCourt, &T.Concrete(), {5, 2});   // forecourt in front of the building
    k.Hoop({-18, 0.1f, 2}, 90);
    k.Hoop({10, 0.1f, 2}, -90);
    // Paths: one straight along the courts, one curving away to the gate.
    k.Ground({-4, 0.02f, 14}, {40, 3.4f}, WHITE, &T.Pavers(), {8, 1});
    for (int i = 0; i < 10; ++i) {
        const float a = i * 0.12f;
        k.Ground({16 + i * 3.0f, 0.02f, 14 - std::sin(a) * 8.0f}, {3.4f, 3.4f}, WHITE, &T.Pavers(), {1, 1}, -a * 40);
    }
    k.Ground({-24, 0.02f, -2}, {3.4f, 34}, WHITE, &T.Pavers(), {1, 7});

    // ---- the SPORTS COMPLEX building (two storeys, cream with a pink bay)
    const Texture2D& cream = T.Facade(AreaTextures::FacadeStyle::Strip, {232, 224, 200, 255}, {60, 120, 80, 255});
    k.Building({-6, 0, -23}, {20, 8, 9}, 0, cream, 5, 2, {210, 204, 186, 255});
    k.Box({9, 4.2f, -23}, {10, 8.4f, 9}, {214, 160, 168, 255});                         // the pink bay
    k.Box({9, 6.2f, -18.4f}, {9.6f, 3.2f, 0.12f}, {60, 110, 70, 255});                     // its green windows
    k.Box({3, 3.3f, -17.6f}, {28, 0.15f, 1.8f}, {200, 196, 186, 255});                    // canopy over the doors
    k.Sign({-6, 4.6f, -18.45f}, {11, 1.3f}, 0, T.Sign("SPORTS COMPLEX", {232, 222, 196, 255}, {226, 140, 40, 255}, 768, 96));
    k.Sign({11, 4.9f, -18.3f}, {1.6f, 0.4f}, 0, T.Sign("SPORTS OFFICE", {40, 90, 160, 255}, {240, 240, 240, 255}, 256, 64));
    k.Sign({-20, 2.4f, -14.0f}, {2.0f, 0.5f}, 0, T.Sign("FITNESS CENTER", {40, 90, 160, 255}, {240, 240, 240, 255}, 256, 64));
    for (int i = 0; i < 4; ++i)   // notice boards by the door
        k.Box({-12 + i * 3.0f, 1.6f, -18.45f}, {1.2f, 1.0f, 0.05f}, {240, 236, 226, 255});
    k.Box({16, 1.3f, -18.4f}, {2.0f, 2.6f, 0.1f}, {50, 46, 44, 255});                    // dark doorway

    // ---- behind: the unfinished frame and the tall beige hostel block
    k.Skeleton({-2, 0, -40}, 7, 3, 5, 0);
    k.Building({32, 0, -22}, {22, 24, 14}, 0,
               T.Facade(AreaTextures::FacadeStyle::Residential, {222, 206, 170, 255}, {150, 170, 180, 255}), 7, 7,
               {200, 188, 160, 255});
    k.Building({50, 0, -4}, {14, 15, 18}, -90,
               T.Facade(AreaTextures::FacadeStyle::Tall, {214, 190, 156, 255}, {80, 140, 90, 255}), 5, 4,
               {190, 178, 150, 255});

    // ---- futsal: chain-link cage with a covered shed beside it
    const Color fencePost{40, 90, 50, 255};
    k.Ground({35, 0.03f, 11}, {26, 18}, {70, 130, 80, 255}, &T.Concrete(), {4, 3});
    k.Fence({22, 0, 2}, {48, 0, 2}, 4.0f, fencePost);
    k.Fence({22, 0, 20}, {48, 0, 20}, 4.0f, fencePost);
    k.Fence({22, 0, 2}, {22, 0, 20}, 4.0f, fencePost);
    k.Fence({48, 0, 2}, {48, 0, 20}, 4.0f, fencePost);
    k.Box({35, 0.8f, 2.4f}, {3.0f, 1.6f, 0.08f}, {240, 240, 240, 255});   // goal frame
    k.Canopy({18, 0, -6}, {34, 0, -6}, 7.0f, {70, 80, 90, 255}, {60, 80, 120, 255});

    // ---- badminton courts: pale green glass-like surface with white lines
    for (int i = 0; i < 2; ++i) {
        const Vector3 c{-40, 0.04f, -6.0f + i * 14.0f};
        k.Box(c, {14, 0.08f, 7}, {150, 196, 186, 255});
        k.Box({c.x, 0.09f, c.z}, {13.4f, 0.005f, 0.05f}, kLine);
        k.Box({c.x, 0.09f, c.z - 3.2f}, {13.4f, 0.005f, 0.05f}, kLine);
        k.Box({c.x, 0.09f, c.z + 3.2f}, {13.4f, 0.005f, 0.05f}, kLine);
        k.Box({c.x, 0.8f, c.z}, {0.04f, 1.55f, 6.4f}, {240, 240, 240, 255});   // net
        for (float z : {-3.3f, 3.3f}) k.Pole({c.x, 0, c.z + z}, 0.03f, 1.55f, {40, 40, 40, 255});
    }

    // ---- hedges, benches, trees, lights
    for (int i = 0; i < 5; ++i) k.Hedge({-30.0f + i * 8.0f, 0, 22}, {5.5f, 1.0f, 1.2f});
    k.Hedge({-22, 0, -16}, {1.4f, 1.1f, 8.0f});
    k.Bench({-12, 0.1f, -14.6f}, 0, kBenchGreen);
    k.Bench({-2, 0.1f, -14.6f}, 0, kBenchGreen);
    k.Bench({6, 0.1f, -14.6f}, 0, kBenchGreen);
    for (int i = 0; i < 4; ++i) k.Bench({24.0f + i * 2.4f, 0, 23}, 0, kBenchGreen);
    k.Bin({14, 0, -14.6f});
    for (int i = 0; i < 6; ++i) k.Tree({-30.0f + i * 9.0f, 0, 30}, 6.0f + (i % 2), 4.2f, 40 + i);
    k.Tree({-26, 0, -12}, 6.5f, 4.0f, 60);
    k.Tree({16, 0, -15}, 5.5f, 3.5f, 61);
    k.Mast({-24, 0, -14}, 22.0f);
    k.Mast({52, 0, 26}, 18.0f);
    k.StreetLamp({12, 0, -14}, 0);
    for (float x : kPathLamps) k.StreetLamp({x, 0, 12.0f}, 0);

}

// ------------------------------------------------------------ roaming data
std::vector<PointLight> SportsComplex::Lamps() const
{
    std::vector<PointLight> l{{{-24, 22.5f, -14}, {2.6f, 2.5f, 2.2f}, 60.0f}, {{52, 18.5f, 26}, {2.6f, 2.5f, 2.2f}, 55.0f},
                              {{13.2f, 5.8f, -14}, {2.4f, 1.9f, 1.2f}, 16.0f}};
    l.push_back({{30, 20.5f, 46}, {2.8f, 2.7f, 2.4f}, 60.0f});
    l.push_back({{-26, 20.5f, 60}, {2.8f, 2.7f, 2.4f}, 60.0f});
    for (float x : kPathLamps) l.push_back({{x + 1.2f, 5.8f, 12}, {2.4f, 1.9f, 1.2f}, 16.0f});
    return l;
}
std::vector<SitSpot> SportsComplex::SitSpots() const
{
    std::vector<SitSpot> s;
    for (float x : {-12.0f, -2.0f, 6.0f}) s.push_back({{x, 0.1f, -14.6f}, 180});
    for (int i = 0; i < 4; ++i) s.push_back({{24.0f + i * 2.4f, 0, 23}, 0});
    return s;
}
std::vector<MapShape> SportsComplex::MapShapes() const
{
    const Color path{196, 176, 172, 255}, court{190, 190, 184, 255}, teal{140, 196, 186, 255};
    return {{{-4, 14}, {40, 3.4f}, path}, {{-24, -2}, {3.4f, 34}, path}, {{-4, 2}, {32, 18}, court}, {{-4, -12.5f}, {24, 9}, court},
            {{-6, -23}, {20, 9}, {232, 224, 200, 255}}, {{9, -23}, {10, 9}, {214, 160, 168, 255}},
            {{32, -22}, {22, 14}, {206, 190, 156, 255}}, {{50, -4}, {18, 14}, {196, 172, 140, 255}},
            {{35, 11}, {26, 18}, {70, 140, 84, 255}}, {{26, -2.8f}, {16, 7}, {80, 96, 130, 255}},
            {{2, 49}, {44, 26}, {96, 160, 84, 255}}, {{2, 49}, {0.6f, 26}, {230, 236, 230, 255}}, {{46, 55}, {15, 17}, {96, 160, 84, 255}},
            {{-42, 43}, {18, 9}, {224, 144, 84, 255}}, {{-42, 43}, {0.6f, 10}, {250, 250, 250, 255}},
            {{-40, -6}, {14, 7}, teal}, {{-40, 8}, {14, 7}, teal}};
}
std::vector<MapPoi> SportsComplex::MapPois() const
{
    const Color c{255, 214, 90, 255};
    return {{{-4, 2}, "Basketball", c}, {{35, 11}, "Futsal", c}, {{-40, 1}, "Badminton", c}, {{9, -20}, "Sports office", c},
            {{2, 49}, "Football", {120, 230, 140, 255}}, {{46, 58}, "Penalties", {120, 230, 140, 255}}, {{-42, 43}, "Volleyball", {120, 230, 140, 255}}, {{-1.5f, 12}, "Sports board", {120, 230, 140, 255}}};
}
std::vector<PickupZone> SportsComplex::PickupZones() const
{
    return {{{-30, 17}, {20, 21}, 10, 4}, {{-56, 18}, {-32, 33}, 8, 1}, {{-20, 24}, {50, 34}, 10, 2}};
}
float SportsComplex::GroundY(float x, float z) const
{
    const bool courts = x > -20 && x < 12 && z > -7 && z < 11;
    const bool forecourt = x > -16 && x < 8 && z > -17 && z < -8;
    return courts || forecourt ? 0.1f : 0.0f;
}

std::vector<VehicleSpot> SportsComplex::Vehicles() const
{
    return {{VehicleKind::Sedan, {24, 0, -9}, -90, {240, 240, 238, 255}}, {VehicleKind::Hatchback, {28, 0, -9}, -90, {60, 110, 170, 255}}};
}
std::vector<NpcSpot> SportsComplex::NpcSpots() const
{
    return {{NpcSpot::Door, {9, 0.1f, -17.4f}, 0},  {NpcSpot::Door, {-8, 0.1f, -17.4f}, 0}, {NpcSpot::Stand, {-10, 0, 13}, 0},
            {NpcSpot::Stand, {4, 0, 13}, 0},        {NpcSpot::Stand, {21, 0, 8}, -90},      {NpcSpot::Stand, {-30, 0, 1}, 90},    {NpcSpot::Stand, {-6, 0, 34}, 180},
            {NpcSpot::Stand, {9, 0, 34.4f}, 180},   {NpcSpot::Stand, {-36, 0, 35}, 180}};
}

std::vector<AreaAction> SportsComplex::Actions() const
{
    return {{4, {-1.5f, 0, 12.4f}, 2.6f, "Read the sports board"}, {1, {2, 0, 35.8f}, 4.0f, "Play football"},
            {2, {46, 0, 50}, 4.5f, "Take penalties"}, {3, {-42, 0, 36.6f}, 4.0f, "Play volleyball"}};
}
ActionResult SportsComplex::Use(int id) { return {ActionResult::Sport, "", id, {}, 0}; }
