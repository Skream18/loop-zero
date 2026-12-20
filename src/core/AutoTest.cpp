// --autotest: presses the outdoor buttons through the same code a player uses
// and checks that each one really does something. Prints PASS / FAIL lines.
#include "actors/NPC.h"
#include "areas/Area.h"
#include "areas/Crowd.h"
#include "core/Game.h"
#include "core/Settings.h"
#include "raymath.h"
#include "roam/Roam.h"
#include "ui/SettingsScreen.h"

#include <cmath>
#include <cstdio>
#include <functional>

int Game::RunAutoTest()
{
    int (Game::*parts[5])() = {&Game::TestWalking, &Game::TestVehicles, &Game::TestPeople, &Game::TestInterior, &Game::TestSports};
    int failed = 0;
    for (int i = 0; i < 5; ++i)
        if (test_.testPart == 0 || test_.testPart == i + 1) failed += (this->*parts[i])();
    std::printf("%s (%d failed)\n", failed ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED", failed);
    std::fflush(stdout);
    return failed ? 1 : 0;
}

int Game::TestWalking()
{
    int failed = 0;
    auto check = [&](bool ok, const std::string& what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str());
        failed += ok ? 0 : 1;
    };
    Roam& r = *roam_;
    constexpr float dt = 1.0f / 60.0f;
    auto run = [&](float seconds, const RoamInput& in) {
        for (int i = 0; i < static_cast<int>(seconds / dt + 0.5f); ++i) r.Update(dt, in, false);
    };
    auto press = [&](const std::function<void(RoamInput&)>& set) {   // one frame down, then released
        RoamInput in;
        set(in);
        r.Update(dt, in, false);
        r.Update(dt, {}, false);
    };
    const RoamInput none;
    auto dist = [](Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); };

    // ---- settings
    {
        Settings a, b;
        a.fov = 81;
        a.shadows = false;
        a.invertY = true;
        a.sfxVolume = 0.25f;
        check(SettingsScreen::Rebind(a, Action::Jump, KEY_V), "settings: jump can be rebound to V");
        check(!SettingsScreen::Rebind(a, Action::Jump, KEY_ESCAPE), "settings: Esc cannot be taken");
        SettingsScreen::Rebind(a, Action::Interact, KEY_W);
        check(a.keys[0] == KEY_E && a.keys[6] == KEY_W, "settings: a key in use is swapped, never doubled");
        const char* path = "autotest_settings.tmp";
        a.Save(path);
        b.Load(path);
        std::remove(path);
        bool same = b.fov == 81 && !b.shadows && b.invertY && b.sfxVolume == 0.25f;
        for (int i = 0; i < kActionCount; ++i) same = same && a.keys[i] == b.keys[i];
        check(same, "settings: save and load give the same values back");
    }

    // ---- time of day
    {
        TimeOfDay t(12.0f);
        check(t.Night() < 0.01f && t.SunDir().y > 0.5f, "time: noon is bright");
        t.SetHour(0.0f);
        check(t.Night() > 0.99f && t.SunDir().y < 0.0f, "time: midnight is dark, the sun is down");
        t.SetHour(23.9f);
        t.Update(60.0f, 20.0f);
        check(t.Hour() < 2.0f, "time: the clock wraps past midnight");
    }

    // ---- every area: walk, stay in bounds, sit on every seat
    const char* names[6] = {"cricket ground", "sports complex", "basement", "block III", "bus stand", "inside block III"};
    for (int i = 0; i < 6; ++i) {
        EnterArea(i);
        const std::string n = std::string(names[i]) + ": ";
        const Area& area = *areas_[static_cast<size_t>(i)];
        const Vector3 start = r.Body().Feet();
        RoamInput go;
        go.move = {0, 1};
        run(1.5f, go);
        check(dist(start, r.Body().Feet()) > 1.0f, n + "W walks forward");
        const BoundingBox b = area.Bounds();
        bool inside = true;
        go.sprint = true;
        for (float yaw : {0.0f, 90.0f, 180.0f, 270.0f}) {
            r.Place(start, yaw);
            run(18.0f, go);
            const Vector3 f = r.Body().Feet();
            inside = inside && f.x >= b.min.x && f.x <= b.max.x && f.z >= b.min.z && f.z <= b.max.z && f.y > -0.1f;
        }
        check(inside, n + "sprinting at every edge never leaves the area");

        crowd_->Enter(i, nullptr);   // nobody in your seat
        int sat = 0;
        const auto seats = area.SitSpots();
        for (const SitSpot& s : seats) {
            const float a = s.yawDeg * DEG2RAD;
            const Vector3 front{s.pos.x - std::sin(a) * 0.9f, 0, s.pos.z - std::cos(a) * 0.9f};
            r.Place(front, 180.0f - s.yawDeg);   // face the seat
            r.Update(dt, none, false);
            press([](RoamInput& in) { in.interact = true; });
            const bool down = r.Body().Sitting();
            press([](RoamInput& in) { in.interact = true; });
            const Vector3 up = r.Body().Feet();
            RoamInput walk;
            walk.move = {0, -1};
            run(1.0f, walk);
            const bool freed = !r.Body().Sitting() && dist(up, r.Body().Feet()) > 0.4f;
            if (down && freed) ++sat;
            else std::printf("      seat at %.1f %.1f: sat=%d walked away=%d\n", s.pos.x, s.pos.z, down, freed);
        }
        check(sat == static_cast<int>(seats.size()), n + "sit and stand up on all " + std::to_string(seats.size()) + " seats");
    }

    // ---- moving, in the open
    EnterArea(0);
    r.Place({0, 0, 15}, 0);
    {
        RoamInput w, s;
        w.move = s.move = {0, 1};
        s.sprint = true;
        run(1.0f, w);
        const float walk = r.Body().Speed();
        run(1.0f, s);
        check(r.Body().Speed() > walk * 1.6f, "Shift sprints");
        run(1.0f, none);
        check(r.Body().Speed() < 0.05f, "you stop when you let go");
        RoamInput jump;
        jump.jump = true;
        r.Update(dt, jump, false);
        float top = 0;
        for (int i = 0; i < 90; ++i) {
            r.Update(dt, none, false);
            top = std::fmax(top, r.Body().Feet().y);
        }
        check(top > 0.6f && r.Body().Grounded(), "Space jumps and you land again");
        const float yaw = r.CamYaw();
        RoamInput look;
        look.look = {100, 0};
        r.Update(dt, look, false);
        check(r.CamYaw() > yaw + 0.1f, "the mouse turns the camera");
        const float hour = r.Hour();
        RoamInput fly;
        fly.context = true;
        run(1.0f, fly);
        check(r.Hour() > hour + 0.5f || r.Hour() < hour, "holding F makes time fly");
    }

    // ---- pick up and throw each kind of object
    for (ThrowKind k : {ThrowKind::Stone, ThrowKind::Bottle, ThrowKind::Can, ThrowKind::Ball}) {
        r.Place({0, 0, 15}, 0);
        r.AddItem(k, {0, 0, 14.4f});
        r.Update(dt, none, false);
        press([](RoamInput& in) { in.interact = true; });
        if (r.Held() < 0) {
            check(false, "E picks an object up");
            continue;
        }
        const size_t id = static_cast<size_t>(r.Held());
        const std::string n = r.Items()[id].Name();
        check(r.Items()[id].held && r.Items()[id].kind == k, "E picks up the " + n);
        RoamInput charge;
        charge.throwHeld = true;
        run(0.8f, charge);
        r.Update(dt, none, false);
        check(r.Held() < 0, "letting go throws the " + n);
        run(14.0f, none);
        const Throwable& t = r.Items()[id];
        const float d = dist(t.pos, {0, 0, 15});
        check(t.resting && d > 5.0f && t.pos.y > 0.0f && t.pos.y < 0.2f,
              "the " + n + " flies, bounces and comes to rest (" + std::to_string(static_cast<int>(d)) + " m)");
    }
    {   // power matters, and Q drops
        float far[2];
        for (int i = 0; i < 2; ++i) {
            r.Place({0, 0, 15}, 0);
            r.GiveStone();
            const size_t id = static_cast<size_t>(r.Held());
            RoamInput charge;
            charge.throwHeld = true;
            run(i ? 1.2f : 0.1f, charge);
            run(8.0f, none);
            far[i] = dist(r.Items()[id].pos, {0, 0, 15});
        }
        check(far[1] > far[0] * 1.8f, "holding longer throws farther");
        r.GiveStone();
        const size_t id = static_cast<size_t>(r.Held());
        press([](RoamInput& in) { in.drop = true; });
        run(3.0f, none);
        check(r.Held() < 0 && r.Items()[id].resting && dist(r.Items()[id].pos, r.Body().Feet()) < 2.5f, "Q drops it at your feet");
    }
    {   // a wall stops a hard throw
        std::vector<BoundingBox> wall{{{-5, 0, -0.05f}, {5, 4, 0.05f}}};
        const ThrowWorld world{&wall, {{-50, 0, -50}, {50, 10, 50}}, [](float, float) { return 0.0f; }};
        Throwable t = Throwable::Make(ThrowKind::Stone, {0, 1, 3}, 0.5f);
        t.resting = false;
        t.vel = {0, 2, -20};
        std::vector<Impact> hits;
        bool through = false;
        for (int i = 0; i < 240 * 8; ++i) {
            StepThrowable(t, 1.0f / 240.0f, world, hits);
            through = through || t.pos.z < 0;
        }
        check(!through && !hits.empty() && t.resting, "a thin wall stops a fast stone");
    }

    // ---- people
    {
        NPC* npc = crowd_->All().front().get();
        auto* ped = dynamic_cast<Pedestrian*>(npc);
        const Vector3 p = npc->GetPosition();
        r.Place({p.x, 0, p.z + 1.4f}, 0);
        r.Update(dt, none, false);
        press([](RoamInput& in) { in.interact = true; });
        check(r.TakeTalkRequest() != nullptr, "E talks to the person in front of you");
        bool reacted = false;
        for (int tries = 0; ped && tries < 6 && !reacted; ++tries) {
            const Vector3 q = npc->GetPosition();
            r.Place({q.x, 0, q.z + 4.0f}, 0);
            r.GiveStone();
            RoamInput charge;
            charge.throwHeld = true;
            run(0.5f, charge);
            for (int i = 0; i < 90; ++i) {
                r.Update(dt, none, false);
                reacted = reacted || ped->Reacting();
            }
        }
        check(reacted, "people react when something lands near or on them");
    }
    {
        RoamInput m;
        m.map = true;
        r.Update(dt, m, false);
        check(r.CloseMap(), "M opens the big map");
    }

    // ---- back in the classroom
    EnterArea(-1);
    Update(dt);
    check(area_ == -1, "back to the classroom");
    return failed;
}
