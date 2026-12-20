// Roam, part two: getting into vehicles, driving them, and what that does to
// everybody else.
#include "roam/Roam.h"

#include "areas/Crowd.h"
#include "audio/AudioManager.h"
#include "raymath.h"
#include "ui/Hud.h"

#include <algorithm>
#include <cmath>

void Roam::EnterVehicle(Vehicle& v)
{
    if (held_ >= 0) {   // both hands on the wheel
        items_[static_cast<size_t>(held_)].held = false;
        items_[static_cast<size_t>(held_)].resting = false;
        items_[static_cast<size_t>(held_)].thrown = true;
        items_[static_cast<size_t>(held_)].vel = {0, 0, 0};
        held_ = -1;
        charge_ = 0.0f;
        charging_ = false;
        avatar_.SetHolding(false);
        avatar_.SetCharge(0.0f);
    }
    driving_ = &v;
    cockpit_ = false;
    lookIdle_ = 10.0f;
    lastVehicleYaw_ = v.YawDeg();
    v.SetLights(clock_.Night() > 0.4f);
    target_ = {};
    c_.crowd.SetPlayerBusy(true);
    c_.audio.PlayUi(Sfx::VehicleDoor, 0.8f);
    c_.hud.Toast(std::string("You are driving the ") + v.Spec().name + ".", 2.0f);
}

bool Roam::LeaveVehicle()
{
    if (std::fabs(driving_->Speed()) > 2.5f) {
        c_.hud.Toast("Slow down before you get out.", 1.8f);
        return false;
    }
    std::vector<BoundingBox> walls = solid_;
    for (const auto& v : *cars_) v->CollectColliders(walls);
    const BoundingBox area = area_->Bounds();
    for (int side = 0; side < 4; ++side) {
        const Vector3 p = driving_->ExitSpot(side);
        const bool clear = p.x > area.min.x + 0.4f && p.x < area.max.x - 0.4f && p.z > area.min.z + 0.4f && p.z < area.max.z - 0.4f &&
                           std::none_of(walls.begin(), walls.end(), [&](const BoundingBox& b) {
                               return b.max.y > 0.4f && b.min.y < 1.7f && p.x > b.min.x - 0.32f && p.x < b.max.x + 0.32f && p.z > b.min.z - 0.32f &&
                                      p.z < b.max.z + 0.32f;
                           });
        if (!clear) continue;
        const float camYaw = camera_.Yaw();
        avatar_.Place({p.x, area_->GroundY(p.x, p.z), p.z}, driving_->YawDeg() - 90.0f);
        camera_.Reset(camYaw);
        driving_->SetLights(false);
        driving_->Park(driving_->Position(), driving_->YawDeg());
        driving_ = nullptr;
        c_.audio.SetEngine(0, 0, 0, false);
        c_.audio.PlayUi(Sfx::VehicleDoor, 0.8f, 0.9f);
        c_.crowd.SetPlayerBusy(false);
        RebuildNav();   // people walk around it where it stands now
        return true;
    }
    c_.hud.Toast("There is no room to get out here.", 1.8f);
    return false;
}

void Roam::UpdateDriving(float dt, const RoamInput& in)
{
    Vehicle& v = *driving_;
    DriveInput d;
    d.throttle = in.move.y;
    d.steer = in.move.x;
    d.handbrake = in.brake;
    std::vector<VehicleEvent> events;
    v.Step(dt, d, solid_, area_->Bounds(), *cars_, events);
    OnVehicleEvents(events);

    if (in.lights) {
        v.ToggleLights();
        c_.audio.PlayUi(Sfx::SwitchClick, 0.6f);
    }
    if (in.view) cockpit_ = !cockpit_;
    if (in.horn) {
        c_.audio.PlayUi(Sfx::Horn, 0.9f, v.Spec().weight > 2 ? 0.72f : 1.0f);
        for (Pedestrian* p : c_.crowd.Walkers()) {   // everybody in front makes way
            const Vector3 l = v.ToLocal(p->GetPosition());
            if (p->CanTalk() && l.x > 0 && l.x < v.Spec().halfLength + 9 && std::fabs(l.z) < v.Spec().halfWidth + 1.2f) MakeWay(*p, l);
        }
    }
    WarnPeople();

    // Damaged engines smoke, hard braking squeals.
    smokeTimer_ -= dt;
    if (v.SideDamage(Pane::Front) > 0.55f && smokeTimer_ <= 0.0f) {
        smokeTimer_ = 0.12f;
        particles_.Puff(v.ToWorld({v.Spec().halfLength * 0.85f, v.Spec().bodyTop + 0.1f, 0}), {0, 2.4f, 0}, {110, 110, 114, 255}, 2, 1.5f);
    }
    if (v.Skidding() && smokeTimer_ <= 0.0f) {
        smokeTimer_ = 0.35f;
        c_.audio.PlayUi(Sfx::Skid, 0.4f);
        particles_.Puff(v.ToWorld({-v.Spec().wheelBase / 2, 0.1f, 0}), {0, 1, 0}, {200, 196, 188, 255}, 5, 1.2f);
    }
    const float rpm = Clamp(std::fabs(v.Speed()) / v.Spec().maxSpeed, 0.0f, 1.0f);
    // Gears: the pitch climbs, drops at each change, and climbs again.
    const float gear = std::fmod(rpm * 4.0f, 1.0f);
    c_.audio.SetEngine(0.9f, rpm < 0.98f ? 0.12f + 0.45f * gear + 0.4f * rpm : 1.0f, std::fabs(v.Throttle()), v.Spec().weight > 2);

    // The repair bay fixes everything while you wait in it.
    BoundingBox bay{};
    const Vector3 at = v.Position();
    const bool inBay = area_->RepairBay(bay) && at.x > bay.min.x && at.x < bay.max.x && at.z > bay.min.z && at.z < bay.max.z;
    if (inBay && v.NeedsRepair() && std::fabs(v.Speed()) < 0.4f) {
        if (repair_ <= 0.0f) c_.audio.PlayUi(Sfx::Repair, 0.7f);
        repair_ += dt / 2.4f;
        if (repair_ >= 1.0f) {
            v.Repair();
            repair_ = 0.0f;
            c_.audio.PlayUi(Sfx::PowerUp, 0.5f);
            c_.hud.Toast("Good as new!");
        }
    } else {
        repair_ = 0.0f;
    }
    parked_ = std::fabs(v.Speed()) < 0.2f && InParkingBay(v);

    // Camera: behind the vehicle, or at the driver's eyes. It swings back behind
    // you when you leave the mouse alone.
    camera_.Turn(-(v.YawDeg() - lastVehicleYaw_) * DEG2RAD);
    lastVehicleYaw_ = v.YawDeg();
    lookIdle_ = in.look.x != 0.0f || in.look.y != 0.0f ? 0.0f : lookIdle_ + dt;
    if (lookIdle_ > 1.4f && (cockpit_ || std::fabs(v.Speed()) > 1.5f || lookIdle_ > 9.0f)) {
        const float back = (90.0f - v.YawDeg()) * DEG2RAD;
        camera_.EaseTo(back, cockpit_ ? -0.06f : -0.2f, 1.0f - std::exp(-3.0f * dt));
    }
    const VehicleSpec& s = v.Spec();
    const Vector3 seat = v.ToWorld(s.seat);
    avatar_.Ride(seat, v.YawDeg() - 90.0f, dt);
    if (cockpit_) {
        camera_.Inside({seat.x, seat.y + s.eyeHeight, seat.z}, c_.settings.fov + 6.0f);
    } else {
        std::vector<BoundingBox> walls = solid_;
        camera_.Update(dt, at, walls, area_->GroundY(at.x, at.z), CeilingY(), false, c_.settings.fov + rpm * 12.0f, s.cameraDistance, s.height + 0.5f);
    }
    if (in.interact || in.contextPressed) LeaveVehicle();
}

bool Roam::InParkingBay(const Vehicle& v) const
{
    for (const ParkingBay& b : area_->ParkingBays()) {
        const float turn = std::fabs(std::remainder(v.YawDeg() - b.yawDeg, 180.0f));
        const Vector3 p = v.Position();
        if (turn < 12.0f && std::fabs(p.x - b.pos.x) < std::max(0.6f, b.size.x / 2 - v.Spec().halfLength + 0.5f) &&
            std::fabs(p.z - b.pos.z) < std::max(0.3f, b.size.y / 2 - v.Spec().halfWidth + 0.15f)) return true;
    }
    return false;
}

void Roam::MakeWay(Pedestrian& p, Vector3 local)
{
    const float a = driving_->YawDeg() * DEG2RAD, side = local.z >= 0 ? 1.0f : -1.0f;
    p.Dodge({std::sin(a) * side, 0, std::cos(a) * side});
    if (!p.HasBubble()) p.Say(p.LineWhen("car"), 2.2f);
}

// People see you coming and jump aside. Nobody is ever run over: at worst they
// are brushed aside and complain about it.
void Roam::WarnPeople()
{
    const Vehicle& v = *driving_;
    const float speed = v.Speed();
    for (Pedestrian* p : c_.crowd.Walkers()) {
        if (!p->CanTalk()) continue;
        const Vector3 l = v.ToLocal(p->GetPosition());
        const float wide = v.Spec().halfWidth, longw = v.Spec().halfLength;
        if (std::fabs(l.x) < longw + 0.3f && std::fabs(l.z) < wide + 0.35f) {
            const float a = v.YawDeg() * DEG2RAD, side = l.z >= 0 ? 1.0f : -1.0f, out = wide + 0.4f - std::fabs(l.z);
            p->Nudge({std::sin(a) * side * out, 0, std::cos(a) * side * out});
            if (std::fabs(speed) > 3.0f && !p->Reacting()) {
                p->React(v.Position(), true);
                p->Say(p->LineWhen("car"), 2.4f);
                c_.audio.Play(Sfx::Thud, p->GetPosition(), 0.5f, 1.3f);
            }
            continue;
        }
        if (std::fabs(speed) < 2.0f || p->Dodging()) continue;
        const float ahead = (speed > 0 ? l.x : -l.x) - longw;
        if (ahead > 0 && ahead < 1.5f + std::fabs(speed) * 0.8f && std::fabs(l.z) < wide + 0.9f) MakeWay(*p, l);
    }
}

void Roam::OnVehicleEvents(const std::vector<VehicleEvent>& events)
{
    for (const VehicleEvent& e : events) {
        switch (e.kind) {
        case VehicleEvent::Crash:
            c_.audio.Play(Sfx::Crash, e.pos, Clamp(e.strength / 9.0f, 0.15f, 1.0f), 0.9f + 0.1f * std::sin(time_ * 9.0f));
            particles_.Puff(e.pos, e.normal, {255, 206, 120, 255}, static_cast<int>(Clamp(e.strength * 2, 3, 20)), 3.0f);
            particles_.Puff(e.pos, e.normal, {150, 146, 140, 255}, 6, 1.6f);
            if (e.strength > 3.0f) {
                camera_.Shake(Clamp(e.strength / 14.0f, 0.1f, 0.7f));
                Scare(e.pos, 9.0f);
            }
            break;
        case VehicleEvent::Crack:
            c_.audio.Play(Sfx::BottleHit, e.pos, 1.0f, 1.4f);
            particles_.Puff(e.pos, e.normal, {220, 240, 246, 255}, 6, 1.4f);
            break;
        case VehicleEvent::Shatter:
            c_.audio.Play(Sfx::Smash, e.pos, 1.0f);
            particles_.Shards(e.pos, e.normal, 26);
            Scare(e.pos, 8.0f);
            break;
        }
    }
}

// Vehicles you are not in: they only move when something rams them.
void Roam::UpdateParkedVehicles(float dt)
{
    std::vector<VehicleEvent> events;
    bool moved = false;
    for (const auto& v : *cars_) {
        if (v.get() == driving_ || !v->Moving()) continue;
        v->Step(dt, {}, solid_, area_->Bounds(), *cars_, events);
        moved = moved || !v->Moving();
    }
    OnVehicleEvents(events);
    if (moved && !driving_) RebuildNav();
}

void Roam::RebuildNav()
{
    std::vector<BoundingBox> solid = area_->FixedColliders();
    for (const auto& v : *cars_)
        if (v.get() != driving_) v->CollectColliders(solid);
    if (sport_) solid.push_back(sport_->Field());   // nobody strolls across a match
    c_.crowd.SetObstacles(solid);
}
