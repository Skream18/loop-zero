// --autotest 5: every game is started the way a player starts it, then played
// to the end by the computer several times, and the player's own controls are
// tried one by one.
#include "areas/Crowd.h"
#include "core/Game.h"
#include "raymath.h"
#include "roam/Roam.h"
#include "sports/Cricket.h"
#include "sports/Football.h"
#include "sports/Volleyball.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>

namespace {
constexpr float dt = 1.0f / 60.0f;

// Plays until the game is over (or the time runs out). False if it broke.
bool PlayOut(Sport& g, float seconds, const SportInput& in = {})
{
    for (float t = 0; t < seconds && !g.Over(); t += dt) {
        g.Update(dt, in);
        g.TakeEvents();
        const Vector3 b = g.Ball().pos;
        if (!std::isfinite(b.x) || !std::isfinite(b.y) || !std::isfinite(b.z) || b.y < -0.5f || b.y > 60) return false;
        for (const auto& a : g.Players())
            if (!std::isfinite(a->pos.x) || !std::isfinite(a->pos.z) || a->pos.y > 3.0f) return false;
    }
    return g.Over();
}
} // namespace

int Game::TestSports()
{
    int failed = 0;
    auto check = [&](bool ok, const std::string& what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what.c_str());
        failed += ok ? 0 : 1;
    };
    Roam& r = *roam_;
    const TextureBank& tex = *textures_;
    auto press = [&](const std::function<void(RoamInput&)>& set) {
        RoamInput in;
        set(in);
        r.Update(dt, in, false);
        r.Update(dt, {}, false);
    };
    auto start = [&](Vector3 at, float yaw, const std::string& prompt, int option) {   // walk up, E, pick from the menu
        r.Place(at, yaw);
        r.Update(dt, {}, false);
        if (std::string(r.Prompt()) != prompt) {
            std::printf("      prompt was \"%s\"\n", r.Prompt());
            return false;
        }
        press([](RoamInput& in) { in.interact = true; });
        if (!r.MenuOpen()) return false;
        press([option](RoamInput& in) { in.choice = option; });
        return r.Playing() != nullptr;
    };

    // ------------------------------------------------------------- starting
    EnterArea(0);
    crowd_->Enter(0, nullptr);
    check(start({-2.5f, 0, 12}, 0, "Play cricket", 0), "cricket: E at the pitch opens the menu and starts a match");
    press([](RoamInput& in) { in.drop = true; });
    check(r.MenuOpen(), "Q asks before leaving a game");
    press([](RoamInput& in) { in.choice = 1; });
    check(!r.Playing(), "and leaves it");
    EnterArea(1);
    crowd_->Enter(1, nullptr);
    check(start({2, 0, 34}, 180, "Play football", 0), "football: E at the entrance starts a match");
    r.EndSport();
    check(start({46, 0, 49}, 180, "Take penalties", 0), "penalties: E at the box starts a shootout");
    r.EndSport();
    check(start({-42, 0, 35.5f}, 180, "Play volleyball", 0), "volleyball: E at the court starts a match");
    r.EndSport();
    r.Place({-1.5f, 0, 14}, 0);
    r.Update(dt, {}, false);
    press([](RoamInput& in) { in.interact = true; });
    press([](RoamInput& in) { in.choice = 0; });
    for (int i = 0; i < 60 && area_ == 1; ++i) {
        r.Update(dt, {}, false);
        if (ActionResult to; r.TakeTravel(to)) Travel(to);
    }
    r.Update(dt, {}, false);
    check(area_ == 0 && std::string(r.Prompt()) == "Play cricket", "the sports board takes you to the cricket");

    // ---- a friend who walks with you joins your team
    EnterArea(1);
    Pedestrian* pal = nullptr;
    for (Pedestrian* p : crowd_->Walkers())
        if (p->Free() && !pal) pal = p;
    pal->OnLoopFlag("npc-follow");
    r.StartSport(1, 0);
    bool joined = false;
    for (const auto& a : r.Playing()->Players()) joined = joined || a->Name() == pal->Name();
    check(joined && !pal->IsVisible(), pal->Name() + " joins your team");
    // ... and the result appears when it ends.
    r.Playing()->SetAuto(true);
    for (int i = 0; i < 60 * 260 && !r.MenuOpen(); ++i) r.Update(dt, {}, false);
    check(r.MenuOpen() && !r.MenuText().empty(), "the result is shown: " + r.MenuText());
    press([](RoamInput& in) { in.choice = 1; });
    check(!r.Playing() && !r.MenuOpen() && pal->IsVisible(), "then you are back on campus, with your friend");

    // ------------------------------------------------------------- football
    {
        int goals = 0, passes = 0, steals = 0;
        bool fine = true;
        for (unsigned i = 0; i < 6; ++i) {
            Football f(tex, 100 + i, 3, {});
            f.SetAuto(true);
            fine = PlayOut(f, 400) && fine;
            goals += f.Goals(0) + f.Goals(1);
            passes += f.Passes();
            steals += f.Steals();
        }
        check(fine, "football: six computer matches finish normally");
        check(goals >= 6 && goals <= 70, "football: a believable number of goals (" + std::to_string(goals) + " in six matches)");
        check(passes > 60 && steals > 20, "football: teams pass (" + std::to_string(passes) + ") and win the ball back (" + std::to_string(steals) + ")");
        // Your own controls, from the kick-off: dribble, shoot, pass.
        Football f(tex, 5, 3, {});
        SportInput in;
        in.camYaw = 90 * DEG2RAD;
        for (int k = 0; k < 100; ++k) f.Update(dt, in);
        check(f.Owner() == 0, "football: you kick off with the ball");
        in.move = {0, 1};
        const float x = f.Players()[0]->pos.x;
        for (int k = 0; k < 25; ++k) f.Update(dt, in);
        check(f.Players()[0]->pos.x > x + 0.7f && Vector3Distance(f.Ball().pos, f.Players()[0]->pos) < 1.4f, "football: you dribble with it");
        const int before = f.Passes();
        if (f.Owner() == 0) {
            in.action = true;
            f.Update(dt, in);
            in.action = false;
        }
        check(f.Passes() == before + 1 && f.Owner() != 0, "football: E passes");
        Football g(tex, 7, 3, {});
        SportInput shot;
        shot.camYaw = 90 * DEG2RAD;
        for (int k = 0; k < 92; ++k) g.Update(dt, shot);
        shot.fire = true;
        for (int k = 0; k < 24; ++k) g.Update(dt, shot);
        const bool had = g.Owner() == 0;
        shot.fire = false;
        g.Update(dt, shot);
        check(had && g.Ball().vel.x > 8, "football: hold and release shoots (" + std::to_string(static_cast<int>(g.Ball().vel.x * 3.6f)) + " km/h)");
    }

    // ------------------------------------------------------------ penalties
    {
        int scored = 0, taken = 0;
        bool fine = true, fair = true;
        for (unsigned i = 0; i < 12; ++i) {
            Penalties p(tex, 40 + i);
            p.SetAuto(true);
            fine = PlayOut(p, 400) && fine;
            fair = fair && p.Scored(0) != p.Scored(1);
            scored += p.Scored(0) + p.Scored(1);
            taken += p.Taken(0) + p.Taken(1);
        }
        const float rate = static_cast<float>(scored) / static_cast<float>(std::max(1, taken));
        check(fine && fair, "penalties: twelve shootouts all end with a winner");
        check(rate > 0.5f && rate < 0.92f, "penalties: the keeper saves some (" + std::to_string(static_cast<int>(rate * 100)) + "% scored)");
        auto shoot = [&](float lookX, float lookY, int hold) {   // aim, charge, release; did it count?
            Penalties p(tex, 3);
            SportInput in;
            in.look = {lookX, lookY};
            p.Update(dt, in);
            in.look = {0, 0};
            in.fire = true;
            for (int k = 0; k < hold; ++k) p.Update(dt, in);
            in.fire = false;
            for (int k = 0; k < 60 * 5 && p.Taken(0) == 0; ++k) p.Update(dt, in);
            return std::pair<int, int>{p.Taken(0), p.Scored(0)};
        };
        check(shoot(0, 0, 40).first == 1, "penalties: aim, hold and release takes the kick");
        check(shoot(-700, 0, 40).second == 0, "penalties: aiming past the post misses");
        check(shoot(0, -150, 60).second == 0, "penalties: too much power goes over the bar");
        // Keeping goal: diving the right way saves more than standing still.
        int dives = 0;
        for (int way = 0; way < 2; ++way) {
            Penalties p(tex, 21);
            SportInput in;
            in.fire = true;
            for (int k = 0; k < 40; ++k) p.Update(dt, in);
            in.fire = false;
            for (int k = 0; k < 60 * 12 && p.Taken(1) == 0; ++k) {
                in.move.x = p.Taken(0) == 1 && p.Ball().vel.z > 8 ? (p.Ball().vel.x < 0 ? -1.0f : 1.0f) : 0.0f;
                p.Update(dt, in);
                const auto a = p.Players()[0]->Playing();
                dives += a == Athlete::Anim::DiveLeft || a == Athlete::Anim::DiveRight ? 1 : 0;
            }
        }
        check(dives > 10, "penalties: A and D make you dive when you are in goal");
    }

    // ----------------------------------------------------------- volleyball
    {
        bool fine = true, rules = true;
        int longest = 0, spikes = 0;
        for (unsigned i = 0; i < 5; ++i) {
            Volleyball v(tex, 60 + i, false, {});
            v.SetAuto(true);
            fine = PlayOut(v, 1500) && fine;
            const int a = v.Points(0), b = v.Points(1);
            rules = rules && std::max(a, b) >= Volleyball::Target && std::abs(a - b) >= 2;
            longest = std::max(longest, v.LongestRally());
            spikes += v.Spikes();
        }
        check(fine && rules, "volleyball: five matches reach 11 points, won by two");
        check(longest >= 6 && spikes > 20, "volleyball: real rallies (longest " + std::to_string(longest) + " touches, " + std::to_string(spikes) + " spikes)");
        // Practice: stand under the ball and click.
        Volleyball v(tex, 9, true, {});
        for (int k = 0; k < 60 * 120 && !v.Over(); ++k) {
            SportInput in;
            in.camYaw = 90 * DEG2RAD;
            const Vector3 me = v.Players()[0]->pos, to = v.Ball().Landing(1.05f);
            if (v.Ball().vel.x < -0.5f) in.move = {Clamp(to.z - me.z, -1, 1), Clamp(to.x - me.x, -1, 1)};
            in.fire = std::hypot(me.x - v.Ball().pos.x, me.z - v.Ball().pos.z) < 1.1f && v.Ball().pos.y < 1.5f && k % 2 == 0;
            v.Update(dt, in);
        }
        check(v.Over() && v.PracticeHits() >= 7, "volleyball: you can pass the practice balls (" + std::to_string(v.PracticeHits()) + " of 12)");
        // You serve first.
        Volleyball s(tex, 12, false, {});
        SportInput in;
        for (int k = 0; k < 150; ++k) s.Update(dt, in);
        in.fire = true;
        for (int k = 0; k < 36; ++k) s.Update(dt, in);
        in.fire = false;
        s.Update(dt, in);
        check(s.Ball().vel.x > 3, "volleyball: hold and release serves over the net");
    }

    // -------------------------------------------------------------- cricket
    {
        bool fine = true, rules = true;
        int runs = 0, wickets = 0, fours = 0, sixes = 0, extras = 0;
        std::string how;
        for (unsigned i = 0; i < 10; ++i) {
            Cricket c(tex, 200 + i, Cricket::Mode::Match, {});
            c.SetAuto(true);
            fine = PlayOut(c, 900) && fine;
            for (int team = 0; team < 2; ++team) {
                const Cricket::Innings& n = c.Score(team);
                runs += n.runs;
                wickets += n.wickets;
                fours += n.fours;
                sixes += n.sixes;
                extras += n.extras;
                rules = rules && n.balls <= Cricket::Overs * 6 && n.wickets <= Cricket::Wickets && n.runs >= n.fours * 4 + n.sixes * 6;
            }
            if (how.find(c.LastWicket()) == std::string::npos) how += c.LastWicket() + " ";
        }
        check(fine, "cricket: ten full matches finish normally");
        check(rules, "cricket: never more than two overs or five wickets");
        check(runs > 120 && runs < 600 && wickets > 8 && fours > 5 && sixes > 0, "cricket: believable scores (20 innings: " + std::to_string(runs) + " runs, " + std::to_string(wickets) +
              " wickets, " + std::to_string(fours) + " fours, " + std::to_string(sixes) + " sixes, " + std::to_string(extras) + " extras)");
        check(how.find("BOWLED") != std::string::npos && how.find("CAUGHT") != std::string::npos, "cricket: out in different ways (" + how + ")");

        // Your batting: the same shots, well timed and badly timed.
        auto bat = [&](float early, bool loft, bool block) {
            Cricket c(tex, 77, Cricket::Mode::Batting, {});
            float release = -1;
            for (int k = 0; k < 60 * 240 && !c.Over(); ++k) {
                SportInput in;
                const Vector3 b = c.Ball().pos, v = c.Ball().vel;
                const bool coming = v.z > 7 && b.z < 5.0f && b.z > -9.5f && std::fabs(b.x) < 2;
                if (!coming) release = -1;
                else if (release < 0) release = 0;
                // Click when the ball is this many seconds (plus the swing) away from the bat.
                if (coming && b.z > 1.0f && (5.1f - b.z) / v.z < 0.125f + early) {
                    in.fire = true;
                    in.sprint = loft;
                    in.move.y = block ? -1.0f : 0.0f;
                }
                in.action = !coming && k % 30 == 0;
                c.Update(dt, in);
                c.TakeEvents();
            }
            return c.Score(0);
        };
        const Cricket::Innings good = bat(0.0f, false, false), loft = bat(0.0f, true, false), bad = bat(0.35f, false, false), block = bat(0.0f, false, true);
        check(good.runs > bad.runs + 5, "cricket: good timing scores (" + std::to_string(good.runs) + " runs), bad timing doesn't (" + std::to_string(bad.runs) + ")");
        check(loft.sixes > good.sixes, "cricket: Shift lifts the ball over the rope (" + std::to_string(loft.sixes) + " sixes)");
        check(block.runs < good.runs, "cricket: S blocks safely (" + std::to_string(block.runs) + " runs)");

        // Your bowling: aim, style, speed; and overstepping.
        auto bowl = [&](int hold, float lookY) {
            Cricket c(tex, 31, Cricket::Mode::Bowling, {});
            int wait = 0;
            for (int k = 0; k < 60 * 400 && !c.Over(); ++k) {
                SportInput in;
                const bool ready = c.Players()[0]->pos.z < -21.5f && std::fabs(c.Players()[0]->vel.z) < 0.1f;
                wait = ready ? wait + 1 : 0;
                if (wait == 10) in.look.y = lookY;
                in.choice = wait == 12 ? 1 : -1;
                in.fire = wait > 15 && wait < 15 + hold;
                c.Update(dt, in);
                c.TakeEvents();
            }
            return c.Score(1);
        };
        {
            const Cricket::Innings fair = bowl(50, 0);
            check(fair.balls == 12, "cricket: you can bowl two overs (" + std::to_string(fair.wickets) + " wickets for " + std::to_string(fair.runs) + ")");
        }
        {
            Cricket c(tex, 31, Cricket::Mode::Bowling, {});
            SportInput in;
            in.fire = true;
            for (int k = 0; k < 75; ++k) c.Update(dt, in);
            in.fire = false;
            for (int k = 0; k < 60 * 12 && c.Score(1).extras == 0; ++k) c.Update(dt, in);
            check(c.Score(1).extras == 1 && c.Score(1).balls == 0, "cricket: holding too long is a no-ball, and the ball is bowled again");
        }
        // Fielding practice, played by running to the ring and pressing the button.
        Cricket f(tex, 15, Cricket::Mode::Fielding, {});
        for (int k = 0; k < 60 * 240 && !f.Over(); ++k) {
            SportInput in;
            in.sprint = true;
            float best = 1e9f;
            Vector3 me{};
            const Vector3 to = f.Ball().pos.y > 0.3f ? f.Ball().Landing(1.2f) : f.Ball().pos;
            for (size_t i = 2; i < 7; ++i) {
                const Vector3 p = f.Players()[i]->pos;
                if (const float d = std::hypot(p.x - to.x, p.z - to.z); d < best) { best = d; me = p; }
            }
            in.move = {Clamp(to.x - me.x, -1, 1), Clamp(-(to.z - me.z), -1, 1)};
            in.fire = k % 8 < 4;
            f.Update(dt, in);
            f.TakeEvents();
        }
        check(f.Over() && f.Catches() >= 1, "cricket: fielding practice works (" + f.Result() + ")");
    }
    EnterArea(-1);
    return failed;
}
