// Roam, part four: starting, playing and leaving the games.
#include "roam/Roam.h"

#include "areas/Crowd.h"
#include "audio/AudioManager.h"
#include "raymath.h"
#include "sports/Cricket.h"
#include "sports/Football.h"
#include "sports/Volleyball.h"
#include "ui/Hud.h"

#include <algorithm>
#include <cmath>

// Which game: 0 cricket, 1 football, 2 penalties, 3 volleyball, 4 the sports board.
void Roam::OpenSport(int game)
{
    panel_ = {};
    panel_.open = true;
    auto choose = [this, game](std::vector<std::string> names) {
        panel_.choices = std::move(names);
        panel_.choices.push_back("Not now");
        const int last = static_cast<int>(panel_.choices.size()) - 1;
        panel_.pick = [this, game, last](int i) {
            panel_.open = false;
            if (i >= 0 && i < last) StartSport(game, i);
        };
    };
    const int pals = static_cast<int>(Recruits().size());
    const std::string team = pals ? "  " + std::to_string(pals) + (pals == 1 ? " friend joins" : " friends join") + " your team." : "  (Friends who walk with you join your team.)";
    switch (game) {
    case 0:
        panel_.title = "Cricket";
        panel_.text = "Pad up!" + team;
        choose({"Full match (two overs a side)", "Batting practice", "Bowling practice", "Fielding practice"});
        break;
    case 1:
        panel_.title = "Five-a-side football";
        panel_.text = "Your team plays in green." + team;
        choose({"Match (3 minutes)", "Long match (6 minutes)"});
        break;
    case 2:
        panel_.title = "Penalty shootout";
        panel_.text = "Five kicks each, then sudden death. You also keep goal.";
        choose({"Start"});
        break;
    case 3:
        panel_.title = "Volleyball";
        panel_.text = "Three against three, first to 11." + team;
        choose({"Match", "Practice (12 balls)"});
        break;
    default:
        panel_.title = "Sports board";
        panel_.text = "Everything you can play on campus. The cricket is at the cricket ground: we'll take you there.";
        panel_.choices = {"Cricket", "Five-a-side football", "Penalty shootout", "Volleyball", "Not now"};
        panel_.pick = [this](int i) {
            panel_.open = false;
            if (i == 0) {
                travel_ = {ActionResult::Travel, "", 0, {-5, 0, 11}, 0};
                travelling_ = true;
            } else if (i > 0 && i < 4) {
                OpenSport(i);
            }
        };
        break;
    }
}

std::vector<Recruit> Roam::Recruits() const
{
    std::vector<Recruit> r;
    for (const Pedestrian* p : c_.crowd.Walkers())
        if (p->Following()) r.push_back({p->Name(), p->Look()});
    return r;
}

void Roam::StartSport(int game, int option)
{
    const unsigned seed = rng_();
    const std::vector<Recruit> friends = Recruits();
    switch (game) {
    case 0: sport_ = std::make_unique<Cricket>(c_.textures, seed, static_cast<Cricket::Mode>(option), friends); break;
    case 1: sport_ = std::make_unique<Football>(c_.textures, seed, option == 0 ? 3.0f : 6.0f, friends); break;
    case 2: sport_ = std::make_unique<Penalties>(c_.textures, seed); break;
    default: sport_ = std::make_unique<Volleyball>(c_.textures, seed, option == 1, friends); break;
    }
    sportGame_ = game;
    sportOption_ = option;
    resultShown_ = false;
    if (held_ >= 0) {   // put down whatever you carried
        Throwable& t = items_[static_cast<size_t>(held_)];
        t.held = t.resting = false;
        t.thrown = true;
        t.vel = {0, 0, 0};
        held_ = -1;
    }
    target_ = {};
    c_.hud.Toast("", 0.0f);   // keep the scoreboard clear
    c_.crowd.ClearField(sport_->Field(), true);
    RebuildNav();
    const SportView v = sport_->View();
    if (v.orbit) camera_.Reset(90 * DEG2RAD);
    else camera_.Reset(v.yaw);
}

void Roam::EndSport()
{
    if (!sport_) return;
    const Vector3 at = sport_->ExitSpot();
    const BoundingBox field = sport_->Field();
    sport_.reset();
    c_.crowd.ClearField(field, false);
    RebuildNav();
    Place(at, sportGame_ == 2 ? 180.0f : sportGame_ == 0 ? 0.0f : 180.0f);
}

void Roam::ShowResult()
{
    resultShown_ = true;
    panel_ = {};
    panel_.open = true;
    panel_.title = "Full time";
    panel_.text = sport_->Result();
    panel_.choices = {"Play again", "Finish"};
    panel_.pick = [this](int i) {
        panel_.open = false;
        if (i == 0) StartSport(sportGame_, sportOption_);
        else EndSport();
    };
}

void Roam::UpdateSport(float dt, const RoamInput& in)
{
    if (in.drop && !sport_->Over()) {   // Q: really leave?
        panel_ = {};
        panel_.open = true;
        panel_.title = "Leave the game?";
        panel_.text = "The score will be lost.";
        panel_.choices = {"Keep playing", "Leave"};
        panel_.pick = [this](int i) {
            panel_.open = false;
            if (i == 1) EndSport();
        };
        return;
    }
    SportInput s;
    s.move = in.move;
    s.look = in.look;
    s.look.x *= c_.settings.mouseSensitivity;
    s.look.y *= c_.settings.mouseSensitivity * (c_.settings.invertY ? -1.0f : 1.0f);
    s.fire = in.throwHeld;
    s.action = in.interact;
    s.jump = in.jump;
    s.sprint = in.sprint;
    s.choice = in.choice;
    s.camYaw = camera_.Yaw();
    sport_->Update(dt, s);
    if (sport_->Over() && resultShown_) {   // the result was closed with Esc
        EndSport();
        return;
    }

    for (const SportEvent& e : sport_->TakeEvents()) c_.audio.Play(e.sfx, e.pos, e.volume, e.pitch);
    steps_ -= dt;
    if (steps_ <= 0.0f) {   // running feet
        steps_ = 0.16f;
        const auto& all = sport_->Players();
        const Athlete& a = *all[static_cast<size_t>(rng_() % all.size())];
        if (Vector3Length(a.vel) > 2.0f && !a.InAir()) c_.audio.Play(Sfx::Footstep, a.pos, 0.6f, 0.85f);
    }

    // The camera glides between the views the game asks for.
    const SportView v = sport_->View();
    const float ease = 1.0f - std::exp(-6.0f * dt);
    sportFocus_ = Vector3Distance(sportFocus_, v.focus) > 30.0f ? v.focus : Vector3Lerp(sportFocus_, v.focus, ease);
    if (!v.orbit) camera_.EaseTo(v.yaw, v.pitch, 1.0f - std::exp(-5.0f * dt));
    camera_.Update(dt, sportFocus_, {}, 0.0f, 1000.0f, false, c_.settings.fov, v.distance, v.height);
    avatar_.Place(sport_->Players()[0]->pos, sport_->Players()[0]->Yaw());   // sounds, map and people follow you

    if (sport_->Over() && !resultShown_) {
        resultWait_ += dt;
        if (resultWait_ > 2.2f) ShowResult();
    } else {
        resultWait_ = 0.0f;
    }
}
