#include "areas/BlockInterior.h"

#include "core/Transform.h"
#include "raymath.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float H = 3.2f;             // ceiling height
constexpr float HallHalf = 2.0f;      // the hallway is 4 m wide
constexpr float Deep = 12.0f;         // outer walls at z = +-12
constexpr float End = 26.0f;          // ends of the hallway
constexpr float DoorHalf = 0.62f, DoorHigh = 2.2f;

const Color kWall{236, 234, 226, 255};
const Color kSkirt{150, 140, 130, 255};
const Color kDoor{206, 176, 104, 255};
const Color kFrame{168, 138, 82, 255};
const Color kWood{132, 92, 60, 255};
const Color kSteel{170, 172, 178, 255};

const char* kSubjects[5] = {"Programming", "History", "Poetry", "Science", "Cricket"};
const Color kBookColours[6] = {{150, 44, 44, 255}, {40, 74, 130, 255}, {46, 110, 74, 255}, {190, 150, 60, 255}, {96, 62, 120, 255}, {60, 62, 70, 255}};
const float kShelfX[5] = {11.0f, 14.0f, 17.0f, 20.0f, 23.0f};

struct Table { float x, z; };
const Table kCanteenTables[] = {{-20.0f, 5.0f}, {-20.0f, 9.2f}, {-16.4f, 5.0f}, {-16.4f, 9.2f}, {-12.8f, 5.6f}, {-12.8f, 9.2f}};
const Table kStudyTables[] = {{2.6f, -9.6f}, {6.6f, -9.6f}, {6.6f, -6.0f}};

BoundingBox Around(Vector3 c, Vector3 size)
{
    const Vector3 h = Vector3Scale(size, 0.5f);
    return {Vector3Subtract(c, h), Vector3Add(c, h)};
}
} // namespace

BlockInterior::BlockInterior(AreaTextures& t) : Area(t)
{
    for (const char* s : {"101", "102", "103", "104", "LIBRARY", "CANTEEN", "EXIT", "ROOF"}) t.Sign(s, {34, 52, 120, 255}, WHITE, 256, 96);
    for (const char* s : kSubjects) t.Sign(s, {96, 64, 40, 255}, {250, 236, 206, 255}, 384, 96);
    t.Sign("CHAI 50   SAMOSA 40   BIRYANI 250   COLD DRINK 80", {40, 70, 50, 255}, {250, 240, 200, 255}, 1024, 96);
    t.Sign("SILENCE PLEASE", {240, 240, 234, 255}, {160, 40, 40, 255}, 512, 96);
    Reset();
}

void BlockInterior::Reset()
{
    rooms_ = {{"101", -End, -13.0f, true, -14.6f, true},   {"102", -13.0f, 0.0f, true, -1.6f, true},
              {"LIBRARY", 0.0f, End, true, 4.0f, false},   {"CANTEEN", -End, -6.0f, false, -8.6f, false},
              {"103", -6.0f, 8.0f, false, 6.2f, true},     {"104", 8.0f, End, false, 23.8f, true}};
    rooms_[0].board = "OOP: Inheritance";
    rooms_[1].board = "Quiz on Monday!";
    rooms_[4].board = "Physics lab report due";
    rooms_[5].projector = true;
    hallLight_ = true;
}

Environment BlockInterior::Light() const
{
    // Very little light of its own, so the switches really matter.
    return {{0, 1, 0}, {0, 0, 0}, {0.09f, 0.093f, 0.10f}, {0.085f, 0.085f, 0.085f}, {0.03f, 0.03f, 0.03f}, 0.0004f, 0.0f};
}

bool BlockInterior::Inside(const Room& r, Vector3 p, float m) const
{
    const float z = p.z * Side(r);
    return p.x > r.x0 - m && p.x < r.x1 + m && z > HallHalf - m && z < Deep + m;
}

bool BlockInterior::QuietZone(Vector3 p) const { return Inside(rooms_[Library], p, 0.0f); }

// ----------------------------------------------------------------- behaviour
void BlockInterior::Update(float dt)
{
    Area::Update(dt);
    fanAngle_ = std::fmod(fanAngle_ + dt * 420.0f, 360.0f);
    for (Room& r : rooms_) {
        r.idle += dt;
        if (r.byPerson && r.wantOpen && r.idle > 2.5f) r.wantOpen = false;   // they close it behind them
        const float want = r.wantOpen ? 1.0f : 0.0f;
        r.open += Clamp(want - r.open, -dt * 2.6f, dt * 2.6f);
    }
}

// Somebody walks here: doors open for them.
void BlockInterior::PersonNear(Vector3 p)
{
    for (Room& r : rooms_) {
        if (std::fabs(p.x - r.doorX) > 0.9f || std::fabs(p.z - Side(r) * HallHalf) > 1.3f) continue;
        if (!r.wantOpen) {
            r.wantOpen = true;
            r.byPerson = true;
        }
        r.idle = 0.0f;
    }
}

std::vector<AreaAction> BlockInterior::Actions() const
{
    std::vector<AreaAction> a;
    for (size_t i = 0; i < rooms_.size(); ++i) {
        const Room& r = rooms_[i];
        const float s = Side(r), in = s * (HallHalf + 0.25f);
        const int id = static_cast<int>(i) * 10;
        a.push_back({id + DoorDev, {r.doorX, 0, s * HallHalf}, 1.5f, r.wantOpen ? "Close the door" : "Open the door"});
        a.push_back({id + LightDev, {r.doorX - 1.5f, 0, in}, 1.1f, r.light ? "Turn the lights off" : "Turn the lights on"});
        a.push_back({id + FanDev, {r.doorX - 2.7f, 0, in}, 1.1f, r.fan ? "Turn the fans off" : "Turn the fans on"});
        if (!r.classroom) continue;
        a.push_back({id + ProjectorDev, {r.x0 + 2.2f, 0, s * 4.6f}, 1.3f, r.projector ? "Turn the projector off" : "Turn the projector on"});
        a.push_back({id + BoardDev, {r.x0 + 0.5f, 0, s * 8.0f}, 1.7f, "Write on the board"});
    }
    a.push_back({HallLightId, {-End + 0.2f, 0, -1.5f}, 1.2f, hallLight_ ? "Turn the hallway lights off" : "Turn the hallway lights on"});
    a.push_back({HallLightId, {End - 0.2f, 0, -1.5f}, 1.2f, hallLight_ ? "Turn the hallway lights off" : "Turn the hallway lights on"});
    a.push_back({ExitId, {-End, 0, 0.3f}, 1.4f, "Go outside"});
    a.push_back({RoofId, {End, 0, 0.3f}, 1.4f, "Take the stairs to the roof"});
    a.push_back({WaterId, {9.5f, 0, HallHalf - 0.3f}, 1.3f, "Drink water"});
    a.push_back({CounterId, {-22.6f, 0, 6.8f}, 2.0f, "Order food"});
    for (int i = 0; i < 5; ++i) a.push_back({ShelfId + i, {kShelfX[i] - 0.5f, 0, -7.6f}, 1.5f, std::string("Take a book: ") + kSubjects[i]});
    return a;
}

ActionResult BlockInterior::Use(int id)
{
    ActionResult out;
    if (id >= ShelfId) {
        out.kind = ActionResult::Book;
        out.arg = id - ShelfId;
        return out;
    }
    switch (id) {
    case HallLightId:
        hallLight_ = !hallLight_;
        out.kind = ActionResult::Switch;
        return out;
    case ExitId: return {ActionResult::Travel, "", 3, {-24, 0, -3.6f}, 180};
    case RoofId: return {ActionResult::Travel, "The roof of Block III", 3, {19.2f, 22.2f, -11.5f}, 180};
    case WaterId: return {ActionResult::Water, "Ahh, cold water.", 0, {}, 0};
    case CounterId: return {ActionResult::Shop, "", 0, {}, 0};
    default: break;
    }
    Room& r = rooms_[static_cast<size_t>(id / 10)];
    switch (id % 10) {
    case DoorDev:
        r.wantOpen = !r.wantOpen;
        r.byPerson = false;       // you decide how it stays
        out.kind = ActionResult::DoorMoved;
        break;
    case LightDev: r.light = !r.light; out.kind = ActionResult::Switch; break;
    case FanDev: r.fan = !r.fan; out.kind = ActionResult::Switch; break;
    case ProjectorDev: r.projector = !r.projector; out.kind = ActionResult::Switch; break;
    default:
        out.kind = ActionResult::Board;
        out.arg = id / 10;
        break;
    }
    return out;
}

void BlockInterior::WriteOnBoard(int board, const std::string& text)
{
    if (board >= 0 && board < RoomCount) rooms_[static_cast<size_t>(board)].board = text;
}

// --------------------------------------------------------------------- walls
std::vector<BoundingBox> BlockInterior::FixedColliders() const
{
    std::vector<BoundingBox> out;
    auto box = [&](float x0, float z0, float x1, float z1, float h = H) {
        out.push_back({{std::min(x0, x1), 0, std::min(z0, z1)}, {std::max(x0, x1), h, std::max(z0, z1)}});
    };
    box(-End - 0.2f, -Deep, -End, Deep);
    box(End, -Deep, End + 0.2f, Deep);
    for (const Room& r : rooms_) {
        const float s = Side(r), w = s * HallHalf;
        box(r.x0, w - 0.1f, r.doorX - DoorHalf, w + 0.1f);          // hallway wall, left and right of the door
        box(r.doorX + DoorHalf, w - 0.1f, r.x1, w + 0.1f);
        if (r.x1 < End) box(r.x1 - 0.1f, w, r.x1 + 0.1f, s * Deep);  // wall to the next room
        box(r.x0, s * Deep, r.x1, s * (Deep + 0.2f));
        if (r.classroom) box(r.x0 + 1.9f, s * 4.6f - 0.3f, r.x0 + 2.5f, s * 4.6f + 0.3f, 1.15f);   // lectern
    }
    box(-23.9f, 3.2f, -23.2f, 10.4f, 1.1f);                          // canteen counter
    for (const Table& t : kCanteenTables) out.push_back(Around({t.x, 0.38f, t.z}, {1.5f, 0.76f, 0.9f}));
    for (const Table& t : kStudyTables) out.push_back(Around({t.x, 0.38f, t.z}, {2.0f, 0.76f, 1.0f}));
    for (float x : kShelfX) box(x - 0.2f, -10.6f, x + 0.2f, -5.0f, 2.2f);
    out.push_back(Around({6.8f, 0.5f, -3.4f}, {1.8f, 1.0f, 0.6f}));   // librarian's desk
    out.push_back(Around({9.5f, 0.7f, HallHalf - 0.3f}, {0.5f, 1.4f, 0.45f}));   // water cooler
    return out;
}

std::vector<BoundingBox> BlockInterior::Colliders() const
{
    std::vector<BoundingBox> out = FixedColliders();
    for (const Room& r : rooms_) {
        const float z = Side(r) * HallHalf;
        if (r.open < 0.6f) out.push_back({{r.doorX - DoorHalf, 0, z - 0.08f}, {r.doorX + DoorHalf, DoorHigh, z + 0.08f}});
    }
    return out;
}

// -------------------------------------------------------------------- lights
std::vector<PointLight> BlockInterior::HallLights() const
{
    std::vector<PointLight> l;
    if (hallLight_)
        for (float x : {-20.0f, -7.0f, 7.0f, 20.0f}) l.push_back({{x, H - 0.25f, 0}, {2.5f, 2.5f, 2.5f}, 12.0f});
    return l;
}

std::vector<PointLight> BlockInterior::LightsOf(const Room& r) const
{
    std::vector<PointLight> l;
    if (r.light) {
        const int n = r.x1 - r.x0 > 16 ? 3 : 2;
        for (int i = 0; i < n; ++i) {
            const float x = r.x0 + (i + 0.5f) * (r.x1 - r.x0) / n;
            l.push_back({{x, H - 0.25f, Side(r) * 7.0f}, {2.4f, 2.3f, 2.1f}, 13.0f});
        }
    }
    if (r.projector) l.push_back({{r.x0 + 1.6f, 1.9f, Side(r) * 8.0f}, {0.5f, 0.65f, 1.0f}, 7.0f});   // the screen glows
    return l;
}

// Everything that shines on people: the nearest 16 are enough.
std::vector<PointLight> BlockInterior::Lights() const
{
    std::vector<PointLight> l = HallLights();
    for (const Room& r : rooms_)
        for (const PointLight& p : LightsOf(r))
            if (l.size() < 16) l.push_back(p);
    return l;
}

// ----------------------------------------------------------------- map, seats
std::vector<SitSpot> BlockInterior::SeatsOf(const Room& r) const
{
    std::vector<SitSpot> s;
    if (r.classroom) {
        const int columns = r.x1 - r.x0 > 16 ? 6 : 4;
        for (int c = 0; c < columns; ++c)
            for (float z : {4.6f, 6.2f, 8.6f, 10.2f}) s.push_back({{r.x0 + 4.8f + c * 1.6f, 0, Side(r) * z}, 90});   // facing the board
    } else if (r.north) {
        for (const Table& t : kStudyTables)
            for (float x : {-0.5f, 0.5f}) {
                s.push_back({{t.x + x, 0, t.z - 0.85f}, 180});
                s.push_back({{t.x + x, 0, t.z + 0.85f}, 0});
            }
    } else {
        for (const Table& t : kCanteenTables) {
            s.push_back({{t.x, 0, t.z - 0.8f}, 180});
            s.push_back({{t.x, 0, t.z + 0.8f}, 0});
        }
    }
    return s;
}

std::vector<SitSpot> BlockInterior::SitSpots() const
{
    std::vector<SitSpot> all;
    for (const Room& r : rooms_)
        for (const SitSpot& s : SeatsOf(r)) all.push_back(s);
    return all;
}

std::vector<MapShape> BlockInterior::MapShapes() const
{
    std::vector<MapShape> m{{{0, 0}, {52, 4}, {226, 222, 210, 255}}};
    const Color c[6] = {{150, 176, 204, 255}, {150, 176, 204, 255}, {190, 160, 120, 255}, {214, 176, 120, 255}, {150, 176, 204, 255}, {150, 176, 204, 255}};
    for (size_t i = 0; i < rooms_.size(); ++i) {
        const Room& r = rooms_[i];
        m.push_back({{(r.x0 + r.x1) / 2, Side(r) * 7}, {r.x1 - r.x0 - 0.3f, 9.8f}, c[i]});
        m.push_back({{r.doorX, Side(r) * 2}, {1.2f, 0.5f}, r.wantOpen ? Color{120, 200, 120, 255} : Color{150, 100, 60, 255}});
    }
    return m;
}

std::vector<MapPoi> BlockInterior::MapPois() const
{
    const Color c{255, 214, 90, 255};
    return {{{-19.5f, -7}, "Room 101", c}, {{-6.5f, -7}, "Room 102", c}, {{13, -7}, "Library", c}, {{-16, 7}, "Canteen", c},
            {{1, 7}, "Room 103", c},       {{17, 7}, "Room 104", c},     {{-25.4f, 0}, "Exit", c}, {{25.4f, 0}, "Roof stairs", c}};
}

std::vector<PickupZone> BlockInterior::PickupZones() const { return {{{-24, -1.4f}, {24, 1.4f}, 0, 3}}; }

std::vector<NpcSpot> BlockInterior::NpcSpots() const
{
    return {{NpcSpot::Door, {-25.4f, 0, 0}, 90},       {NpcSpot::Door, {25.3f, 0, 0.4f}, -90}, {NpcSpot::Stand, {-18, 0, 1.4f}, 0},
            {NpcSpot::Stand, {0, 0, -1.4f}, 180},      {NpcSpot::Stand, {8.6f, 0, 1.3f}, -90}, {NpcSpot::Stand, {16, 0, -1.4f}, 180},
            {NpcSpot::Stand, {12.4f, 0, -7.4f}, -90},  {NpcSpot::Stand, {18.4f, 0, -8.6f}, -90}, {NpcSpot::Wait, {-22.4f, 0, 5.0f}, 90},
            {NpcSpot::Wait, {-21.6f, 0, 8.6f}, 90}};
}

// ------------------------------------------------------------------- drawing
void BlockInterior::Draw(AreaKit& k) const
{
    const Vector3 eye = k.R().ViewCentre();
    k.R().SetLights(HallLights());
    DrawHall(k);
    for (const Room& r : rooms_) {
        // Closed rooms you are not in cannot be seen.
        if (r.open > 0.01f || Inside(r, eye, 0.5f)) {
            k.R().SetLights(LightsOf(r));
            DrawRoom(k, r);
        }
        k.R().SetLights(HallLights().empty() ? LightsOf(r) : HallLights());
        DrawDoor(k, r);
    }
    k.R().SetLights(Lights());   // for the people
}

void BlockInterior::DrawHall(AreaKit& k) const
{
    const AreaTextures& T = k.T();
    k.Ground({0, 0, 0}, {End * 2, HallHalf * 2}, {232, 228, 218, 255}, &k.TB().Terrazzo(), {42, 3.4f});
    k.R().Draw(Shape::Quad, xf::Compose({0, H, 0}, {End * 2, HallHalf * 2, 1}, {90, 0, 0}), WHITE,
               Surface{&T.CeilingTile(), {86, 6.6f}});
    for (float x : {-20.0f, -7.0f, 7.0f, 20.0f})
        k.Glow({x, H - 0.01f, 0}, {1.2f, 0.02f, 0.35f}, {255, 252, 244, 255}, hallLight_ ? 2.4f : 0.08f);

    // The hallway's own side of the walls (the rooms draw theirs).
    for (const Room& r : rooms_) {
        const float s = Side(r), z = s * (HallHalf - 0.05f);
        auto piece = [&](float x0, float x1, float y0, float y1) {
            k.Box({(x0 + x1) / 2, (y0 + y1) / 2, z}, {x1 - x0, y1 - y0, 0.1f}, kWall, &k.TB().Plaster(), {(x1 - x0) / 2, (y1 - y0) / 2});
            if (y0 == 0) k.Box({(x0 + x1) / 2, 0.07f, z - s * 0.01f}, {x1 - x0, 0.14f, 0.1f}, kSkirt);
        };
        piece(r.x0, r.doorX - DoorHalf, 0, H);
        piece(r.doorX + DoorHalf, r.x1, 0, H);
        piece(r.doorX - DoorHalf, r.doorX + DoorHalf, DoorHigh, H);
        k.Sign({r.doorX, 2.55f, s * (HallHalf - 0.115f)}, {r.classroom ? 0.7f : 1.3f, 0.3f}, s > 0 ? 180.0f : 0.0f,
               T.Sign(r.name, {34, 52, 120, 255}, WHITE, 256, 96));
        k.Box({r.doorX + 2.4f, 1.6f, s * (HallHalf - 0.12f)}, {1.4f, 0.9f, 0.04f}, {150, 112, 70, 255});   // notice board
        for (int i = 0; i < 4; ++i)
            k.Box({r.doorX + 1.95f + i * 0.3f, 1.62f + 0.12f * (i % 2 ? 1 : -1), s * (HallHalf - 0.145f)}, {0.22f, 0.3f, 0.01f},
                  i % 2 ? Color{250, 246, 220, 255} : Color{200, 224, 240, 255});
    }
    // Both ends: the way out and the stairs to the roof.
    for (float e : {-1.0f, 1.0f}) {
        k.Box({e * End, H / 2, 0}, {0.1f, H, HallHalf * 2}, kWall, &k.TB().Plaster(), {2, 1.6f});
        k.Box({e * (End - 0.07f), 1.1f, 0.3f}, {0.06f, 2.2f, 1.7f}, e < 0 ? Color{96, 130, 140, 255} : Color{130, 60, 50, 255});
        k.Box({e * (End - 0.11f), 1.1f, 0.3f}, {0.03f, 2.2f, 0.04f}, {40, 44, 50, 255});
        for (float z : {0.1f, 0.5f}) k.Box({e * (End - 0.13f), 1.05f, z}, {0.04f, 0.4f, 0.04f}, kSteel);
        k.Sign({e * (End - 0.12f), 2.5f, 0.3f}, {1.1f, 0.4f}, e < 0 ? 90.0f : -90.0f, T.Sign(e < 0 ? "EXIT" : "ROOF", {34, 52, 120, 255}, WHITE, 256, 96), 0.6f);
        k.Box({e * (End - 0.07f), 1.25f, -1.5f}, {0.03f, 0.16f, 0.12f}, {250, 250, 250, 255});             // light switch
        k.Box({e * (End - 0.09f), hallLight_ ? 1.27f : 1.23f, -1.5f}, {0.02f, 0.06f, 0.05f}, hallLight_ ? Color{120, 220, 130, 255} : Color{210, 90, 80, 255});
    }
    // Water cooler.
    k.Box({9.5f, 0.55f, HallHalf - 0.32f}, {0.42f, 1.1f, 0.4f}, {222, 226, 230, 255});
    k.Ball({9.5f, 1.3f, HallHalf - 0.32f}, {0.17f, 0.24f, 0.17f}, {120, 180, 220, 255});
    k.Box({9.5f, 0.86f, HallHalf - 0.54f}, {0.2f, 0.05f, 0.06f}, {60, 110, 190, 255});
    k.Bin({10.3f, 0, HallHalf - 0.4f});
    for (float x : {-20.5f, 14.0f}) k.Pot({x, 0, -HallHalf + 0.45f});
}

void BlockInterior::DrawDoor(AreaKit& k, const Room& r) const
{
    const float s = Side(r), z = s * HallHalf;
    for (float e : {-1.0f, 1.0f}) k.Box({r.doorX + e * DoorHalf, DoorHigh / 2, z}, {0.07f, DoorHigh, 0.24f}, kFrame);
    k.Box({r.doorX, DoorHigh, z}, {DoorHalf * 2 + 0.07f, 0.08f, 0.24f}, kFrame);
    // The leaf turns on its hinge, into the room.
    const float smooth = r.open * r.open * (3 - 2 * r.open);
    const Matrix hinge = xf::Pose({r.doorX - DoorHalf + 0.04f, 0, z}, -s * 100.0f * smooth);
    auto part = [&](Vector3 c, Vector3 size, Color col) { k.R().Draw(Shape::Cube, MatrixMultiply(xf::Compose(c, size), hinge), col); };
    part({0.58f, 1.08f, 0}, {1.15f, 2.14f, 0.05f}, kDoor);
    part({0.3f, 1.4f, 0}, {0.14f, 0.8f, 0.06f}, {150, 180, 190, 255});
    for (float e : {-1.0f, 1.0f}) {
        part({1.02f, 1.02f, e * 0.05f}, {0.14f, 0.03f, 0.04f}, kSteel);
        part({0.58f, 0.14f, e * 0.028f}, {1.1f, 0.2f, 0.01f}, kSteel);
    }
}

void BlockInterior::DrawRoom(AreaKit& k, const Room& r) const
{
    const float s = Side(r), w = r.x1 - r.x0, d = Deep - HallHalf, cx = (r.x0 + r.x1) / 2, cz = s * (HallHalf + d / 2);
    const AreaTextures& T = k.T();
    k.Ground({cx, 0, cz}, {w, d}, {236, 232, 222, 255}, &k.TB().Terrazzo(), {w / 1.2f, d / 1.2f});
    k.R().Draw(Shape::Quad, xf::Compose({cx, H, cz}, {w, d, 1}, {90, 0, 0}), WHITE, Surface{&T.CeilingTile(), {w / 0.6f, d / 0.6f}});
    const Color wall = r.classroom ? Color{196, 214, 226, 255} : r.north ? Color{232, 222, 200, 255} : Color{240, 214, 176, 255};
    auto piece = [&](Vector3 c, Vector3 size) { k.Box(c, size, wall, &k.TB().Plaster(), {std::max(size.x, size.z) / 2, size.y / 2}); };
    piece({r.x0 + 0.05f, H / 2, cz}, {0.1f, H, d});
    piece({r.x1 - 0.05f, H / 2, cz}, {0.1f, H, d});
    piece({cx, H / 2, s * (Deep - 0.05f)}, {w, H, 0.1f});
    const float z = s * (HallHalf + 0.05f);
    piece({(r.x0 + r.doorX - DoorHalf) / 2, H / 2, z}, {r.doorX - DoorHalf - r.x0, H, 0.1f});
    piece({(r.x1 + r.doorX + DoorHalf) / 2, H / 2, z}, {r.x1 - r.doorX - DoorHalf, H, 0.1f});
    piece({r.doorX, (H + DoorHigh) / 2, z}, {DoorHalf * 2, H - DoorHigh, 0.1f});

    // Windows in the outer wall, ceiling lights, fans and the switches.
    for (int i = 0; i < static_cast<int>(w / 4.2f); ++i) {
        const float x = r.x0 + 2.6f + i * 4.2f;
        k.Box({x, 1.85f, s * (Deep - 0.1f)}, {2.0f, 1.3f, 0.06f}, {96, 80, 62, 255});
        k.Glow({x, 1.85f, s * (Deep - 0.13f)}, {1.86f, 1.16f, 0.03f}, {150, 196, 224, 255}, 0.5f);
        k.Box({x, 1.85f, s * (Deep - 0.15f)}, {0.05f, 1.16f, 0.03f}, {96, 80, 62, 255});
    }
    const int lamps = w > 16 ? 3 : 2;
    for (int i = 0; i < lamps; ++i) {
        const float x = r.x0 + (i + 0.5f) * w / lamps;
        k.Glow({x, H - 0.01f, cz}, {1.3f, 0.02f, 0.5f}, {255, 250, 236, 255}, r.light ? 2.4f : 0.06f);
        const Vector3 hub{x + 1.6f, H - 0.45f, cz};
        k.Pole({hub.x, hub.y, hub.z}, 0.02f, 0.45f, kSteel);
        k.Ball(hub, {0.14f, 0.07f, 0.14f}, kSteel);
        for (int b = 0; b < 3; ++b) {
            const Matrix m = MatrixMultiply(xf::Compose({0.5f, 0, 0}, {0.85f, 0.015f, 0.14f}), xf::Pose(hub, (r.fan ? fanAngle_ : 20.0f) + b * 120.0f));
            k.R().Draw(Shape::Cube, m, {206, 204, 196, 255});
        }
    }
    const bool on[2] = {r.light, r.fan};
    for (int i = 0; i < 2; ++i) {
        const float x = r.doorX - 1.5f - i * 1.2f;
        k.Box({x, 1.25f, s * (HallHalf + 0.12f)}, {0.12f, 0.16f, 0.03f}, WHITE);
        k.Box({x, on[i] ? 1.27f : 1.23f, s * (HallHalf + 0.14f)}, {0.05f, 0.06f, 0.02f}, on[i] ? Color{120, 220, 130, 255} : Color{210, 90, 80, 255});
    }
    if (r.classroom) DrawClassroom(k, r);
    else if (r.north) DrawLibrary(k, r);
    else DrawCanteen(k, r);
}

void BlockInterior::DrawClassroom(AreaKit& k, const Room& r) const
{
    const float s = Side(r);
    // Whiteboard (or the projector's picture) on the front wall.
    const Vector3 b{r.x0 + 0.13f, 1.7f, s * 8.0f};
    k.Box(b, {0.05f, 1.6f, 4.0f}, {176, 178, 182, 255});
    k.Sign({b.x + 0.03f, b.y, b.z}, {3.9f, 1.5f}, 90, k.TB().Whiteboard());
    if (r.projector) k.Sign({b.x + 0.04f, b.y, b.z}, {2.7f, 1.5f}, 90, k.TB().Slide(), 1.0f);
    k.Box({b.x + 0.05f, 0.88f, b.z}, {0.1f, 0.03f, 3.0f}, kSteel);
    // Lectern with the projector switch, and the projector on the ceiling.
    k.Box({r.x0 + 2.2f, 0.55f, s * 4.6f}, {0.55f, 1.1f, 0.6f}, kWood, &k.TB().Wood());
    k.Box({r.x0 + 2.2f, 1.14f, s * 4.6f}, {0.6f, 0.05f, 0.7f}, {90, 62, 42, 255});
    k.Box({r.x0 + 4.6f, H - 0.3f, s * 8.0f}, {0.4f, 0.16f, 0.36f}, {230, 230, 232, 255});
    k.Ball({r.x0 + 4.39f, H - 0.3f, s * 8.0f}, {0.03f, 0.06f, 0.06f}, r.projector ? Color{200, 220, 255, 255} : Color{40, 44, 50, 255});

    const Color seats[3] = {{240, 196, 40, 255}, {50, 110, 190, 255}, {50, 130, 80, 255}};
    int n = 0;
    for (const SitSpot& p : SeatsOf(r)) {   // writing-tablet chairs, facing the board
        const Color c = seats[(n++ * 7 + r.name[2]) % 3];
        k.Box({p.pos.x, 0.45f, p.pos.z}, {0.44f, 0.05f, 0.46f}, c);
        k.Box({p.pos.x + 0.23f, 0.8f, p.pos.z}, {0.05f, 0.46f, 0.44f}, c);
        k.Box({p.pos.x + 0.02f, 0.22f, p.pos.z}, {0.34f, 0.42f, 0.05f}, {44, 46, 52, 255});
        k.Box({p.pos.x - 0.2f, 0.7f, p.pos.z - 0.3f}, {0.42f, 0.03f, 0.26f}, kWood);
    }
}

void BlockInterior::DrawCanteen(AreaKit& k, const Room&) const
{
    const AreaTextures& T = k.T();
    k.Box({-23.55f, 0.53f, 6.8f}, {0.7f, 1.06f, 7.2f}, {186, 120, 70, 255}, &k.TB().Wood(), {4, 1});
    k.Box({-23.55f, 1.08f, 6.8f}, {0.8f, 0.05f, 7.3f}, {226, 222, 212, 255});
    k.Sign({-25.85f, 2.6f, 6.8f}, {7.6f, 0.6f}, 90, T.Sign("CHAI 50   SAMOSA 40   BIRYANI 250   COLD DRINK 80", {40, 70, 50, 255}, {250, 240, 200, 255}, 1024, 96), 0.5f);
    // Samosas, the chai pot, biryani degh, cups, and a drinks fridge.
    k.Box({-23.55f, 1.12f, 4.4f}, {0.5f, 0.03f, 0.7f}, kSteel);
    for (int i = 0; i < 8; ++i) k.Ball({-23.68f + 0.24f * (i / 4), 1.18f, 4.18f + 0.15f * (i % 4)}, {0.08f, 0.06f, 0.06f}, {206, 150, 70, 255});
    k.Pole({-23.55f, 1.1f, 6.0f}, 0.16f, 0.3f, kSteel);
    k.Ball({-23.55f, 1.42f, 6.0f}, {0.15f, 0.07f, 0.15f}, kSteel);
    k.Ball({-23.55f, 1.26f, 7.4f}, {0.3f, 0.2f, 0.3f}, {150, 100, 60, 255});
    for (int i = 0; i < 5; ++i) k.Pole({-23.4f, 1.1f, 8.6f + i * 0.14f}, 0.045f, 0.09f, {244, 244, 240, 255});
    k.Box({-25.5f, 1.0f, 3.0f}, {0.8f, 2.0f, 1.0f}, {190, 40, 44, 255});
    k.Glow({-25.08f, 1.1f, 3.0f}, {0.03f, 1.5f, 0.8f}, {200, 230, 255, 255}, 0.8f);
    for (int i = 0; i < 9; ++i) k.Pole({-25.04f, 0.5f + 0.45f * (i / 3), 2.75f + 0.25f * (i % 3)}, 0.05f, 0.24f, kBookColours[i % 6]);

    for (const Table& t : kCanteenTables) {
        k.Box({t.x, 0.74f, t.z}, {1.5f, 0.05f, 0.9f}, {220, 216, 206, 255});
        k.Pole({t.x, 0, t.z}, 0.06f, 0.72f, {70, 72, 78, 255});
        k.Box({t.x, 0.03f, t.z}, {0.7f, 0.05f, 0.7f}, {70, 72, 78, 255});
        for (float e : {-0.8f, 0.8f}) {
            k.Box({t.x, 0.46f, t.z + e}, {0.5f, 0.05f, 0.42f}, {200, 60, 50, 255});
            k.Pole({t.x, 0, t.z + e}, 0.04f, 0.45f, {70, 72, 78, 255});
        }
    }
}

void BlockInterior::DrawLibrary(AreaKit& k, const Room&) const
{
    const AreaTextures& T = k.T();
    for (int i = 0; i < 5; ++i) {
        const float x = kShelfX[i];
        k.Box({x, 1.1f, -7.8f}, {0.06f, 2.2f, 5.6f}, {110, 76, 48, 255});
        for (int level = 0; level < 5; ++level) k.Box({x, 0.1f + level * 0.5f, -7.8f}, {0.42f, 0.04f, 5.6f}, {126, 88, 56, 255});
        for (float z : {-10.6f, -5.0f}) k.Box({x, 1.1f, z}, {0.42f, 2.2f, 0.06f}, {110, 76, 48, 255});
        for (float e : {-1.0f, 1.0f})
            for (int level = 0; level < 4; ++level)
                for (int b = 0; b < 7; ++b) {   // runs of books in different colours
                    const int h = (i * 31 + level * 17 + b * 7 + (e > 0 ? 3 : 0));
                    k.Box({x + e * 0.11f, 0.29f + level * 0.5f, -10.2f + b * 0.8f}, {0.15f, 0.28f + 0.03f * (h % 4), 0.5f + 0.08f * (h % 4)}, kBookColours[h % 6]);
                }
        k.Sign({x - 0.22f, 2.05f, -5.5f}, {0.9f, 0.22f}, -90, T.Sign(kSubjects[i], {96, 64, 40, 255}, {250, 236, 206, 255}, 384, 96));
        k.Sign({x, 2.0f, -4.96f}, {0.42f, 0.16f}, 0, T.Sign(kSubjects[i], {96, 64, 40, 255}, {250, 236, 206, 255}, 384, 96));
    }
    k.Box({6.8f, 0.5f, -3.4f}, {1.8f, 1.0f, 0.6f}, kWood, &k.TB().Wood(), {2, 1});
    k.Box({6.4f, 1.1f, -3.4f}, {0.3f, 0.2f, 0.22f}, kBookColours[1]);
    k.Sign({6.6f, 2.3f, -Deep + 0.2f}, {2.6f, 0.5f}, 0, T.Sign("SILENCE PLEASE", {240, 240, 234, 255}, {160, 40, 40, 255}, 512, 96));
    for (const Table& t : kStudyTables) {
        k.Box({t.x, 0.74f, t.z}, {2.0f, 0.05f, 1.0f}, kWood, &k.TB().Wood(), {2, 1});
        for (float x : {-0.9f, 0.9f}) k.Box({t.x + x, 0.36f, t.z}, {0.06f, 0.72f, 0.8f}, {70, 50, 36, 255});
        k.Box({t.x - 0.4f, 0.79f, t.z + 0.1f}, {0.3f, 0.05f, 0.22f}, kBookColours[2]);
        k.Pole({t.x, 0.76f, t.z}, 0.02f, 0.35f, {50, 70, 60, 255});
        k.Glow({t.x, 1.12f, t.z}, {0.3f, 0.08f, 0.16f}, {255, 226, 160, 255}, 1.4f);
        for (float x : {-0.5f, 0.5f})
            for (float e : {-1.0f, 1.0f}) {
                k.Box({t.x + x, 0.45f, t.z + e * 0.85f}, {0.44f, 0.05f, 0.42f}, {120, 80, 52, 255});
                k.Box({t.x + x, 0.78f, t.z + e * 1.06f}, {0.44f, 0.5f, 0.04f}, {120, 80, 52, 255});
                k.Box({t.x + x, 0.22f, t.z + e * 0.85f}, {0.36f, 0.42f, 0.04f}, {90, 60, 40, 255});
            }
    }
}

void BlockInterior::DrawTransparent(AreaKit& k) const
{
    const Vector3 eye = k.R().ViewCentre();
    for (const Room& r : rooms_) {
        if (!r.classroom || r.board.empty() || r.projector || !(r.open > 0.01f || Inside(r, eye, 0.5f))) continue;
        k.R().SetLights(LightsOf(r));
        const Texture2D& ink = k.TB().Label(r.board);
        const float w = std::min(3.4f, 0.5f * static_cast<float>(ink.width) / static_cast<float>(ink.height));
        k.R().Draw(Shape::Quad, xf::Compose({r.x0 + 0.185f, 1.95f, Side(r) * 8.0f}, {w, w * ink.height / ink.width, 1}, {0, 90, 0}),
                   {30, 50, 130, 255}, Surface{&ink, {1, 1}, 0.0f, 1.0f, 1.0f, false});
        k.R().SetLights(Lights());
    }
}
