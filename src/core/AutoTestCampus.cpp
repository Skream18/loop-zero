// --autotest, continued: vehicles (part 2), people (part 3) and interiors
// (part 4). Everything goes through the buttons a player would press.
#include "areas/BlockInterior.h"
#include "areas/Crowd.h"
#include "core/Game.h"
#include "raymath.h"
#include "roam/Roam.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <set>
#include <string>

namespace {
constexpr float dt = 1.0f / 60.0f;
float Dist(Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); }

struct Tester {
    Roam& r;
    int failed = 0;

    void Check(bool ok, const std::string& what)
    {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str());
        failed += ok ? 0 : 1;
    }
    void Run(float seconds, const RoamInput& in = {})
    {
        for (int i = 0; i < static_cast<int>(seconds / dt + 0.5f); ++i) r.Update(dt, in, false);
    }
    void Press(const std::function<void(RoamInput&)>& set)
    {
        RoamInput in;
        set(in);
        r.Update(dt, in, false);
        r.Update(dt, {}, false);
    }
    void E() { Press([](RoamInput& in) { in.interact = true; }); }
    void Choose(int i) { Press([i](RoamInput& in) { in.choice = i; }); }
    // Walk up to something and look at it: stand 'off' metres away in direction yaw.
    void StandBefore(Vector3 at, float yaw, float off)
    {
        const float a = yaw * DEG2RAD;
        r.Place({at.x - std::sin(a) * off, 0, at.z + std::cos(a) * off}, yaw);
        r.Update(dt, {}, false);
    }
    bool Prompt(const std::string& what) const { return std::string(r.Prompt()).find(what) != std::string::npos; }
};
} // namespace

int Game::TestVehicles()
{
    Tester t{*roam_};
    Roam& r = *roam_;
    EnterArea(4);
    crowd_->Enter(4, nullptr);   // an empty yard for the driving tests
    t.Check(r.Vehicles().size() >= 30, "the bus stand has " + std::to_string(r.Vehicles().size()) + " vehicles");

    auto find = [&](const char* name) -> Vehicle* {
        for (auto& v : r.Vehicles())
            if (std::string(v->Spec().name) == name) return v.get();
        return nullptr;
    };
    RoamInput gas, brake, left, stop;
    gas.move = {0, 1};
    brake.move = {0, -1};
    left.move = {-1, 1};
    stop.brake = true;

    float top[4] = {};
    const char* types[4] = {"bus", "sedan", "hatchback", "pickup truck"};
    for (int i = 0; i < 4; ++i) {
        Vehicle* v = find(types[i]);
        const std::string n = types[i];
        if (!v) {
            t.Check(false, "there is a " + n);
            continue;
        }
        const Vector3 home = v->Position();
        const float homeYaw = v->YawDeg();
        const Vector3 door = v->ExitSpot(0);
        r.Place(door, 0);
        r.Update(dt, {}, false);
        const bool prompt = t.Prompt("Drive the " + n);
        t.E();
        t.Check(prompt && r.Driving() == v, "E gets you into the " + n);
        v->Park({-20, 0, 33}, 0);   // a clear straight
        t.Run(2.0f, gas);
        const float fast = v->Speed();
        t.Check(fast > 3.0f && v->Position().x > -17, n + ": W accelerates (" + std::to_string(static_cast<int>(v->SpeedKmh())) + " km/h after 2 s)");
        t.Run(3.0f, gas);
        top[i] = v->Speed();
        t.Press([](RoamInput& in) { in.interact = true; });
        t.Check(r.Driving() != nullptr, n + ": you cannot jump out at speed");
        t.Run(0.5f, brake);
        t.Check(v->Braking() && v->Speed() < top[i] - 1.0f, n + ": S brakes, with brake lights");
        t.Run(5.0f, stop);
        t.Check(std::fabs(v->Speed()) < 0.1f, n + ": the handbrake stops it");
        v->Park({-20, 0, 33}, 0);
        t.Run(1.5f, brake);
        t.Check(v->Speed() < -1.0f, n + ": S from standstill reverses");
        v->Park({-20, 0, 20}, 0);
        t.Run(2.5f, left);
        t.Check(v->YawDeg() > 15.0f, n + ": A steers left");
        t.Run(5.0f, stop);
        t.E();
        t.Check(!r.Driving() && v->DistanceTo(r.Body().Feet()) > 0.2f && v->DistanceTo(r.Body().Feet()) < 3.0f, n + ": E gets you out, beside it");
        v->Park(home, homeYaw);
        v->Repair();
    }
    t.Check(top[1] > top[0] * 1.3f && top[2] != top[1] && top[3] < top[1], "each type handles differently (speeds " + std::to_string(static_cast<int>(top[0] * 3.6f)) + ", " +
            std::to_string(static_cast<int>(top[1] * 3.6f)) + ", " + std::to_string(static_cast<int>(top[2] * 3.6f)) + ", " + std::to_string(static_cast<int>(top[3] * 3.6f)) + " km/h)");

    // ---- crash, damage, repair
    Vehicle* car = find("sedan");
    Vehicle* bus = find("bus");
    r.EnterVehicle(*car);
    car->Park({25, 0, 8}, 0);   // straight at the Chemistry building
    t.Run(4.0f, gas);
    t.Check(car->Damage() > 0.05f && car->Position().x < 52.5f, "driving into a building damages the car and stops it");
    t.Check(car->BrokenPanes() > 0, "a hard crash breaks its windows");
    const float damaged = car->Damage();
    car->Park({35, 0, 21.5f}, 0);
    t.Run(4.0f);
    t.Check(damaged > 0 && !car->NeedsRepair(), "waiting in the repair bay fixes damage and windows");
    t.Press([](RoamInput& in) { in.lights = true; });
    std::vector<PointLight> lamps;
    car->AddLights(lamps);
    t.Check(car->LightsOn() && lamps.size() == 2, "L switches the headlights on, and they light the road");
    t.Press([](RoamInput& in) { in.lights = true; });
    car->Park({-8.5f, 0, bus->Position().z + 0.2f}, 0);   // ram a parked bus
    const Vector3 busWas = bus->Position();
    t.Run(1.2f, gas);
    t.Check(bus->Damage() > 0 || Dist(busWas, bus->Position()) > 0.02f, "ramming another vehicle affects both");
    bus->Park(busWas, 0);
    bus->Repair();
    // ---- parking
    for (const VehicleSpot& s : areas_[4]->Vehicles()) (void)s;
    car->Park({-47.0f, 0, -34.0f + 2 * 5.2f}, 180);
    t.Run(0.2f);
    t.Check(r.Parked(), "an empty parking space notices a parked car");
    t.Run(0.2f);
    t.E();

    // ---- bus windows and stones
    r.Place({bus->Position().x - 1.0f, 0, bus->Position().z - 1.25f - 1.9f}, 180);
    bool cracked = false, broken = false;
    for (int i = 0; i < 8 && !broken; ++i) {
        Vehicle* last = r.Vehicles()[0].get();
        Throwable stone = Throwable::Make(ThrowKind::Stone, {last->Position().x + 0.9f, 2.3f, last->Position().z - 3.0f}, 0.5f);
        stone.resting = false;
        stone.vel = {0, 1.0f, 7.0f};
        std::vector<Impact> hits;
        std::vector<VehicleEvent> events;
        for (int s = 0; s < 240; ++s) {
            stone.vel.y -= 9.81f / 240.0f;
            stone.pos = Vector3Add(stone.pos, Vector3Scale(stone.vel, 1.0f / 240.0f));
            last->HitBy(stone, hits, events);
        }
        for (const VehicleEvent& e : events) {
            cracked = cracked || e.kind == VehicleEvent::Crack;
            broken = broken || e.kind == VehicleEvent::Shatter;
        }
    }
    t.Check(cracked && broken, "a stone cracks a bus window, and a second one breaks it");
    const int before = r.Vehicles()[0]->BrokenPanes();
    EnterArea(3);
    EnterArea(4);
    t.Check(before > 0 && r.Vehicles()[0]->BrokenPanes() == before, "the window is still broken when you come back");
    roam_->Leave();
    roam_->ResetWorld();
    EnterArea(4);
    t.Check(r.Vehicles()[0]->BrokenPanes() == 0, "a new time loop has undamaged buses");

    // ---- a real throw at a bus, with the mouse button
    {
        r.Place({0.9f, 0, 10.6f}, 0);   // facing the side of the last bus (z = 7)
        bool hit = false;
        for (int tries = 0; tries < 4 && !hit; ++tries) {
            r.GiveStone();
            RoamInput up;
            up.look = {0, tries == 0 ? -40.0f : 0.0f};
            r.Update(dt, up, false);
            RoamInput charge;
            charge.throwHeld = true;
            t.Run(0.9f, charge);
            t.Run(1.5f);
            for (const Pane& p : r.Vehicles()[5]->Panes()) hit = hit || p.state != Pane::Intact;
        }
        t.Check(hit, "throwing stones at a bus damages its windows");
    }
    // ---- people get out of the way
    {
        crowd_->Enter(4, areas_[4].get());
        int hurt = 0, dodged = 0;
        Vehicle* v = find("sedan");
        r.EnterVehicle(*v);
        for (int i = 0; i < 6; ++i) {
            Pedestrian* p = crowd_->Walkers()[static_cast<size_t>(i + 4)];
            const Vector3 at = p->GetPosition();
            v->Park({at.x - 12, 0, at.z}, 0);
            bool jumped = false;
            for (int f = 0; f < 110; ++f) {
                r.Update(dt, gas, false);
                jumped = jumped || p->Dodging() || p->Reacting();
                if (v->Covers(p->GetPosition(), -0.15f) && p->IsVisible()) ++hurt;
            }
            dodged += jumped ? 1 : 0;
        }
        t.Check(dodged >= 4, "people jump out of the way (" + std::to_string(dodged) + " of 6)");
        t.Check(hurt == 0, "nobody is ever driven over");
        v->Park({-20, 0, 33}, 0);
        t.Run(1.0f);
        r.LeaveVehicle();
    }
    // ---- the gate on the main road
    {
        t.StandBefore({64.1f, 0, 36.0f}, 180, 1.2f);
        const bool prompt = t.Prompt("Open the gate");
        auto closed = [&] {
            for (const BoundingBox& b : areas_[4]->Colliders())
                if (b.min.z > 37 && b.max.z > 46 && b.min.x > 63 && b.max.x < 65) return true;
            return false;
        };
        const bool was = closed();
        t.E();
        t.Run(1.5f);
        t.Check(prompt && was && !closed(), "the gate opens and lets you through");
    }
    return t.failed;
}

int Game::TestPeople()
{
    Tester t{*roam_};
    Roam& r = *roam_;
    std::set<std::string> names;
    std::set<int> traits;
    size_t people = 0;
    for (int i = 0; i < 6; ++i) {
        EnterArea(i);
        for (const Pedestrian* p : crowd_->Walkers()) {
            names.insert(p->Name());
            traits.insert(static_cast<int>(p->Personality()));
            ++people;
        }
    }
    t.Check(names.size() == people && people >= 60, std::to_string(people) + " people on campus, all with their own name");
    t.Check(traits.size() == 6, "all six personalities are there");

    // ---- watch each area for a few minutes
    std::set<int> seen;
    bool chat = false, waited = false, went = false, came = false, stuck = false;
    for (int area : {3, 4, 5}) {
        EnterArea(area);
        r.Place(area == 5 ? Vector3{24, 0, 0} : area == 4 ? Vector3{-70, 0, 50} : Vector3{50, 0, 45}, 0);
        std::vector<bool> inside(crowd_->Walkers().size(), false);
        for (int f = 0; f < 60 * 100; ++f) {
            r.Update(dt, {}, false);
            for (size_t i = 0; i < crowd_->Walkers().size(); ++i) {
                const Pedestrian* p = crowd_->Walkers()[i];
                seen.insert(p->Doing());
                chat = chat || (p->Doing() == Pedestrian::Partner && p->HasBubble());
                waited = waited || p->Doing() == Pedestrian::Wait;
                const bool in = p->Doing() == Pedestrian::Inside;
                went = went || (in && !inside[i]);
                came = came || (!in && inside[i]);
                inside[i] = in;
                // Nobody may stand inside a wall.
                if (f % 120 == 0 && p->IsVisible() && p->Free() && p->Doing() != Pedestrian::Sit && !p->IsWalking())
                    for (const BoundingBox& b : areas_[static_cast<size_t>(area)]->FixedColliders()) {
                        const Vector3 q = p->GetPosition();
                        stuck = stuck || (b.max.y > 1.0f && b.min.y < 1.0f && q.x > b.min.x + 0.05f && q.x < b.max.x - 0.05f && q.z > b.min.z + 0.05f && q.z < b.max.z - 0.05f);
                    }
            }
        }
    }
    t.Check(seen.count(Pedestrian::Walk) && seen.count(Pedestrian::Sit), "people stroll and sit down on benches and chairs");
    t.Check(chat, "friends stop and talk to each other");
    t.Check(waited, "people wait at the bus stand");
    t.Check(went && came, "people go into buildings and come out again");
    t.Check(!stuck, "nobody walks into a wall");
    t.Check(seen.count(Pedestrian::Teach) > 0, "a lecturer is teaching");

    // ---- talking and walking together
    EnterArea(3);
    Pedestrian* p = nullptr;
    for (Pedestrian* q : crowd_->Walkers())
        if (q->Free() && q->CanTalk() && !p) p = q;
    if (p) {
        bool talk = false;
        for (int tries = 0; tries < 10 && !talk; ++tries) {
            const Vector3 at = p->GetPosition();
            r.Place({at.x, 0, at.z + 1.2f}, 0);
            r.Update(dt, {}, false);
            if (t.Prompt("Talk")) t.E();
            talk = r.TakeTalkRequest() != nullptr;
        }
        t.Check(talk, "E starts a conversation");
        std::set<std::string> lines;
        for (int i = 0; i < 12; ++i) {
            p->PrepareTalk();
            lines.insert(p->Dialogue().Node(0).line + p->Dialogue().Node(2).line);
        }
        t.Check(lines.size() > 3, "they say something different each time");
        t.Check(p->Dialogue().Node(0).choices.size() >= 4, "you can greet, ask, hear news and invite them along");
        p->OnLoopFlag("npc-follow");
        r.Place({30, 0, 30}, 90);
        t.Run(45.0f);
        t.Check(p->Following() && Dist(p->GetPosition(), r.Body().Feet()) < 4.0f, std::string(p->Name()) + " walks with you when asked");
        p->OnLoopFlag("npc-stop-follow");
        t.Run(1.0f);
        t.Check(!p->Following(), "and stops when you say so");
    }
    // ---- fewer people are out late at night
    EnterArea(3);
    r.Place({50, 0, 45}, 0);
    auto out = [&] {
        int n = 0;
        for (const Pedestrian* q : crowd_->Walkers()) n += q->IsVisible() ? 1 : 0;
        return n;
    };
    r.SetHour(11);
    const int day = out();
    for (int i = 0; i < 90; ++i) {
        r.SetHour(23);
        t.Run(1.0f);
    }
    t.Check(out() < day, "at night people go home (" + std::to_string(day) + " out by day, " + std::to_string(out()) + " at night)");
    return t.failed;
}

int Game::TestInterior()
{
    Tester t{*roam_};
    Roam& r = *roam_;
    auto& block = static_cast<BlockInterior&>(*areas_[5]);

    // ---- walk in through the front door
    EnterArea(3);
    t.StandBefore({-24, 0, -4.8f}, 0, 1.2f);
    const bool prompt = t.Prompt("Enter Academic Block III");
    t.E();
    for (int i = 0; i < 60 && area_ == 3; ++i) {
        r.Update(dt, {}, false);
        if (ActionResult to; r.TakeTravel(to)) Travel(to);
    }
    t.Check(prompt && area_ == 5, "the front door of Block III takes you inside");
    crowd_->Enter(5, nullptr);   // nobody in the way for the next checks

    auto use = [&](const std::string& what, int skip) {   // find the nth action with this text, stand by it, press E
        for (const AreaAction& a : block.Actions()) {
            if (a.prompt.find(what) == std::string::npos || skip-- > 0) continue;
            for (float yaw : {0.0f, 90.0f, 180.0f, 270.0f})
                for (float off : {0.9f, 0.6f}) {
                    const float k = yaw * DEG2RAD;
                    const Vector3 p{a.pos.x - std::sin(k) * off, 0, a.pos.z + std::cos(k) * off};
                    bool clear = true;
                    for (const BoundingBox& b : block.Colliders())
                        clear = clear && !(p.x > b.min.x - 0.3f && p.x < b.max.x + 0.3f && p.z > b.min.z - 0.3f && p.z < b.max.z + 0.3f);
                    if (!clear) continue;
                    r.Place(p, yaw);
                    r.Update(dt, {}, false);
                    if (!t.Prompt(what)) continue;
                    t.E();
                    return true;
                }
            return false;
        }
        return false;
    };

    // ---- doors: closed ones stop you, open ones don't, and they stay put
    int opened = 0, stopped = 0, passed = 0;
    for (int i = 0; i < BlockInterior::RoomCount; ++i) {
        const AreaAction door = [&] {
            for (const AreaAction& a : block.Actions()) if (a.id == i * 10) return a;
            return AreaAction{};
        }();
        const float yaw = door.pos.z < 0 ? 0.0f : 180.0f;
        RoamInput walk;
        walk.move = {0, 1};
        t.StandBefore(door.pos, yaw, 1.1f);
        t.Run(1.5f, walk);
        if (std::fabs(r.Body().Feet().z) < 2.0f) ++stopped;
        t.StandBefore(door.pos, yaw, 1.1f);
        if (t.Prompt("Open the door")) t.E();
        if (block.DoorOpen(i)) ++opened;
        else std::printf("      door %d: prompt was \"%s\"\n", i, r.Prompt());
        t.Run(0.6f);
        t.Run(1.5f, walk);
        if (std::fabs(r.Body().Feet().z) > 2.6f) ++passed;
    }
    t.Check(stopped == 6, "closed doors stop you (" + std::to_string(stopped) + " of 6)");
    t.Check(opened == 6 && passed == 6, "E opens all six doors and you can walk through (" + std::to_string(passed) + " of 6)");
    t.Run(20.0f);
    bool stay = true;
    for (int i = 0; i < BlockInterior::RoomCount; ++i) stay = stay && block.DoorOpen(i);
    t.Check(stay, "doors stay the way you left them");
    t.Check(use("Close the door", 0) && !block.DoorOpen(0), "E closes a door again");
    use("Open the door", 0);
    t.Run(0.6f);

    // ---- every switch
    const size_t lit = block.Lights().size();
    t.Check(use("Turn the hallway lights off", 0) && !block.LightOn(-1) && block.Lights().size() < lit + 1, "the hallway light switch works");
    t.Check(use("Turn the hallway lights on", 1) && block.LightOn(-1), "the second hallway switch works too");
    int lights = 0, fans = 0, projectors = 0;
    for (int i = 0; i < 6; ++i) lights += use("Turn the lights off", 0) ? 1 : 0;
    for (int i = 0; i < 6; ++i) fans += use("Turn the fans off", 0) ? 1 : 0;
    for (int i = 0; i < 3; ++i) projectors += use("Turn the projector on", 0) ? 1 : 0;
    bool dark = true;
    for (int i = 0; i < 6; ++i) dark = dark && !block.LightOn(i);
    t.Check(lights == 6 && dark, "all six room lights switch off (" + std::to_string(lights) + ")");
    t.Check(fans == 6, "all six fan switches work (" + std::to_string(fans) + ")");
    t.Check(projectors == 3, "the projectors switch on (" + std::to_string(projectors) + " more)");

    // ---- board, canteen, library, water
    t.Check(use("Write on the board", 0) && r.MenuOpen(), "the whiteboard opens a menu");
    t.Choose(1);
    t.Check(!r.MenuOpen() && block.BoardText(0) == "Quiz on Monday!", "and your text is on the board");
    const int money = r.Rupees();
    t.Check(use("Order food", 0) && r.MenuOpen(), "the canteen counter has a menu");
    t.Choose(1);
    t.Check(r.Rupees() == money - 40 && r.Energy() > 30, "a samosa costs Rs 40 and gives energy");
    int served = 0;
    for (int i = 0; i < 8; ++i)
        if (use("Order food", 0)) {
            t.Choose(2);
            ++served;
        }
    t.Check(r.Rupees() >= 0 && r.Rupees() < 250 && served == 8, "you cannot spend money you don't have (Rs " + std::to_string(r.Rupees()) + " left)");
    int books = 0;
    for (const char* s : {"Programming", "History", "Poetry", "Science", "Cricket"}) {
        if (!use(std::string("Take a book: ") + s, 0) || !r.MenuOpen()) continue;
        const std::string page = r.MenuText();
        t.Choose(0);
        if (r.MenuOpen() && r.MenuText() != page) ++books;
        t.Choose(1);
        if (r.MenuOpen()) --books;
    }
    t.Check(books == 5, "all five shelves have books you can read and put back (" + std::to_string(books) + ")");
    t.Check(use("Drink water", 0) && r.Energy() > 0, "the water cooler works");
    for (const SitSpot& s : block.SitSpots()) {
        if (!block.QuietZone(s.pos)) continue;
        const float a = s.yawDeg * DEG2RAD;
        r.Place({s.pos.x - std::sin(a) * 0.2f, 0, s.pos.z - std::cos(a) * 0.2f}, 180.0f - s.yawDeg);
        r.Update(dt, {}, false);
        t.E();
        break;
    }
    const float hour = r.Hour();
    t.Press([](RoamInput& in) { in.contextPressed = true; });
    t.Check(r.Body().Sitting() && r.Hour() > hour + 0.4f, "F studies at a library table, and time passes");
    t.E();

    // ---- up to the roof and down again
    t.Check(use("Take the stairs to the roof", 0), "the stairs to the roof can be used");
    for (int i = 0; i < 60 && area_ == 5; ++i) {
        r.Update(dt, {}, false);
        if (ActionResult to; r.TakeTravel(to)) Travel(to);
    }
    crowd_->Enter(3, nullptr);
    RoamInput run;
    run.move = {0, 1};
    run.sprint = true;
    bool up = area_ == 3;
    for (float yaw : {0.0f, 90.0f, 180.0f, 270.0f}) {
        r.Place({0, 22.2f, -13}, yaw, true);
        t.Run(12.0f, run);
        up = up && r.Body().Feet().y > 22.0f;
    }
    t.Check(up, "you can walk on the roof, and the railing keeps you there");
    r.Place({19.2f, 22.2f, -12.0f}, 0, true);
    r.Update(dt, {}, false);
    t.Check(t.Prompt("Take the stairs down"), "the stairs lead down again");

    // ---- people use the doors too
    EnterArea(5);
    block.Reset();
    bool walked = false;
    for (int f = 0; f < 60 * 60 && !walked; ++f) {
        r.Update(dt, {}, false);
        for (int i = 0; i < BlockInterior::RoomCount; ++i) walked = walked || block.DoorOpen(i);
    }
    t.Check(walked, "students open doors and go into rooms by themselves");
    return t.failed;
}
