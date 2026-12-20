#include "roam/Roam.h"

#include "actors/NPC.h"
#include "areas/Crowd.h"
#include "audio/AudioManager.h"
#include "core/Transform.h"
#include "gameplay/Reactions.h"
#include "raymath.h"
#include "rlgl.h"
#include "ui/Hud.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr float kPickReach = 1.5f;
constexpr float kSitReach = 1.5f;
constexpr float kTalkReach = 2.2f;
constexpr float kNameReach = 3.5f;
constexpr float kChargeTime = 1.1f;
constexpr float kShadowExtent = 42.0f;
constexpr float kViewDistance = 260.0f;

float Flat(Vector3 a, Vector3 b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }
} // namespace

Roam::Roam(const Context& c) : c_(c), avatar_(c.textures), sky_(c.meshes), roamHud_(c.hud) {}

float Roam::CeilingY() const { return Outdoor() ? 1000.0f : area_->Bounds().max.y; }

void Roam::Enter(Area& area, int index)
{
    area_ = &area;
    cars_ = &fleet_.For(index, area.Vehicles());
    driving_ = nullptr;
    sport_.reset();
    panel_ = {};
    travelling_ = false;
    seat_ = -1;
    c_.audio.SetEngine(0, 0, 0, false);
    c_.crowd.SetPlayerBusy(false);
    WarmUpTexts();
    solid_ = area.Colliders();
    seats_ = area.SitSpots();
    shapes_ = area.MapShapes();
    pois_ = area.MapPois();
    lamps_ = area.Lamps();
    npcSteps_.clear();
    particles_.Clear();
    held_ = -1;
    charge_ = 0.0f;
    charging_ = aiming_ = bigMap_ = false;
    talkRequest_ = nullptr;
    target_ = {};
    actions_ = area.Actions();
    walls_ = solid_;
    for (const auto& v : *cars_) v->CollectColliders(walls_);
    RebuildNav();
    const Vector3 eye = area.SpawnEye(), to = area.SpawnTarget();
    Place(eye, std::atan2(to.x - eye.x, -(to.z - eye.z)) * RAD2DEG);
    Populate();
    c_.lighting.SetFreeze(0.0f);
    c_.lighting.SetMood(1.0f);
    ApplyLight();
}

void Roam::Leave()
{
    area_ = nullptr;
    sport_.reset();
    cars_ = nullptr;
    driving_ = nullptr;
    panel_ = {};
    travelling_ = false;
    fade_ = 0.0f;
    c_.audio.SetEngine(0, 0, 0, false);
    items_.clear();
    held_ = -1;
    target_ = {};
    talkRequest_ = nullptr;
    c_.lighting.DisableShadow();
    c_.kit.SetNight(0.0f);
}

void Roam::ResetWorld()
{
    driving_ = nullptr;
    cars_ = nullptr;
    fleet_.Reset();
    wallet_ = 1000;
    energy_ = 0.0f;
}

void Roam::Place(Vector3 feet, float yawDeg, bool keepHeight)
{
    if (!keepHeight) feet.y = area_->GroundY(feet.x, feet.z);
    avatar_.Place(feet, -yawDeg);
    camera_.Reset(yawDeg * DEG2RAD);
    camera_.Update(1.0f, feet, solid_, feet.y, CeilingY(), false, c_.settings.fov);
}

// ------------------------------------------------------------- loose objects
void Roam::Populate()
{
    items_.clear();
    rng_.seed(4711);
    auto rnd = [this](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); };
    for (const PickupZone& z : area_->PickupZones()) {
        for (int i = 0; i < z.stones + z.others; ++i) {
            Vector3 p{};
            bool ok = false;
            for (int tries = 0; tries < 20 && !ok; ++tries) {   // not inside a wall or a bench
                p = {rnd(z.min.x, z.max.x), 0, rnd(z.min.y, z.max.y)};
                ok = std::none_of(walls_.begin(), walls_.end(), [&](const BoundingBox& b) {
                    return p.x > b.min.x - 0.3f && p.x < b.max.x + 0.3f && p.z > b.min.z - 0.3f && p.z < b.max.z + 0.3f;
                });
                for (const AreaAction& a : actions_) ok = ok && Flat(a.pos, p) > 1.7f;   // keep doorways clear
            }
            if (!ok) continue;
            p.y = area_->GroundY(p.x, p.z);
            const ThrowKind others[3] = {ThrowKind::Bottle, ThrowKind::Can, ThrowKind::Ball};
            items_.push_back(Throwable::Make(i < z.stones ? ThrowKind::Stone : others[(i - z.stones) % 3], p, rnd(0, 1)));
        }
    }
}

void Roam::AddItem(ThrowKind kind, Vector3 at) { items_.push_back(Throwable::Make(kind, at, 0.5f)); }

void Roam::GiveStone()
{
    AddItem(ThrowKind::Stone, avatar_.Feet());
    held_ = static_cast<int>(items_.size()) - 1;
    items_.back().held = true;
}

ThrowWorld Roam::Physics() const
{
    return {&solid_, area_->Bounds(), [this](float x, float z) { return area_->GroundY(x, z); }};
}

Vector3 Roam::ThrowOrigin() const
{
    const Vector3 right{std::cos(camera_.Yaw()), 0, std::sin(camera_.Yaw())};
    return Vector3Add(Vector3Add(avatar_.Feet(), {0, 1.75f, 0}), Vector3Scale(right, 0.25f));
}

Vector3 Roam::ThrowVelocity(float charge) const
{
    const Vector3 aim = Vector3Add(camera_.Camera().position, Vector3Scale(camera_.Forward(), 30.0f));
    Vector3 dir = Vector3Normalize(Vector3Subtract(aim, ThrowOrigin()));
    dir.y += 0.16f;   // a natural arc
    return Vector3Scale(Vector3Normalize(dir), Lerp(5.0f, 20.0f, charge));
}

void Roam::UpdateItems(float dt)
{
    const ThrowWorld world = Physics();
    std::vector<Impact> impacts;
    std::vector<VehicleEvent> events;
    for (Throwable& t : items_) {
        if (t.held) {
            t.pos = avatar_.HandPosition();
            continue;
        }
        if (!t.resting) {
            const int steps = std::max(1, static_cast<int>(std::ceil(dt * 240.0f)));   // small steps: never through a wall
            for (int s = 0; s < steps && !t.resting; ++s) {
                const Vector3 before = t.pos;
                StepThrowable(t, dt / static_cast<float>(steps), world, impacts);
                for (const auto& v : *cars_)
                    if (v.get() != driving_) v->HitBy(t, impacts, events);
                HitPeople(t, before);
            }
        } else if (t.thrown) {
            // Put things back once you have left them behind.
            t.lying += dt;
            if (t.lying > 60.0f && Flat(t.pos, avatar_.Feet()) > 25.0f && Flat(t.home, avatar_.Feet()) > 12.0f) {
                t.pos = t.home;
                t.thrown = false;
            }
        }
    }
    for (const Impact& i : impacts) OnImpact(i);
    OnVehicleEvents(events);
    particles_.Update(dt);
}

void Roam::HitPeople(Throwable& t, Vector3 before)
{
    const float speed = Vector3Length(t.vel);
    if (speed < 2.0f) return;
    for (const auto& npc : c_.crowd.All()) {
        const Vector3 p = npc->GetPosition();
        if (!npc->IsVisible()) continue;
        if (t.pos.y > p.y + 1.85f || Flat(t.pos, p) > 0.32f + t.radius || Flat(before, p) < 0.3f) continue;
        Vector3 n = Vector3Subtract(before, p);
        n.y = 0;
        n = Vector3Normalize(n);
        t.pos = before;
        t.vel = Vector3Add(Vector3Scale(n, speed * 0.2f), {0, 0.6f, 0});   // drops off them
        auto* person = dynamic_cast<Pedestrian*>(npc.get());
        if (!person) return;
        person->React(avatar_.Feet(), true);
        Bark(*person, true);
        c_.audio.Play(Sfx::Thud, t.pos, 0.7f, 1.2f);
        particles_.Puff(t.pos, n, {255, 236, 160, 255}, 8, 1.6f);   // cartoon stars, nobody gets hurt
        return;
    }
}

void Roam::OnImpact(const Impact& i)
{
    const float loud = Clamp(i.speed / 9.0f, 0.15f, 1.0f);
    Sfx s = Sfx::StoneHit;
    if (i.kind == ThrowKind::Bottle) s = Sfx::BottleHit;
    if (i.kind == ThrowKind::Can) s = Sfx::CanHit;
    if (i.kind == ThrowKind::Ball) s = Sfx::BallBounce;
    c_.audio.Play(s, i.pos, loud, 0.9f + 0.2f * std::sin(time_ * 31.0f));
    const Color dust = i.ground ? Color{176, 152, 118, 255} : Color{206, 202, 194, 255};
    particles_.Puff(i.pos, i.normal, dust, 4 + static_cast<int>(loud * 10), 0.6f + loud * 1.6f);
    if (i.kind == ThrowKind::Stone && !i.ground && i.speed > 7.0f)
        particles_.Puff(i.pos, i.normal, {255, 214, 120, 255}, 6, 3.0f);   // sparks
    if (i.speed > 2.5f) {
        Scare(i.pos, 4.5f);
        KeepQuiet(true);
    }
}

void Roam::Scare(Vector3 at, float radius)
{
    for (const auto& npc : c_.crowd.All()) {
        auto* p = dynamic_cast<Pedestrian*>(npc.get());
        if (!p || p->Reacting() || !p->CanTalk() || Flat(p->GetPosition(), at) > radius) continue;
        p->React(at, false);
        Bark(*p, false);
    }
}

void Roam::Bark(Pedestrian& who, bool hit)
{
    if (barkCooldown_ > 0.0f && !hit) return;
    const std::string text = who.LineWhen(hit ? "hit" : "near");
    who.Say(text, 2.6f);
    if (hit) c_.reactions.Say(who.Name(), text, 2.6f, true);
    barkCooldown_ = 3.0f;
}

// ------------------------------------------------------------- what E does
Roam::Target Roam::FindTarget() const
{
    Target best;
    if (avatar_.Sitting()) return best;
    const Vector3 feet = avatar_.Feet(), fwd = avatar_.Forward();
    float bestD = 1e9f;
    if (NPC* npc = c_.crowd.InFront(feet, fwd, kTalkReach)) {
        best.kind = Target::Person;
        best.npc = npc;
        bestD = Flat(npc->GetPosition(), feet);
    }
    auto better = [&](Vector3 p, float reach) {
        const float d = Flat(p, feet);
        if (d > reach || d >= bestD || std::fabs(p.y - feet.y) > 1.6f) return false;
        // Behind your back only counts if it is right at your feet.
        if (d > 0.5f && ((p.x - feet.x) * fwd.x + (p.z - feet.z) * fwd.z) / d < -0.2f) return false;
        bestD = d;
        return true;
    };
    if (held_ < 0)
        for (size_t i = 0; i < items_.size(); ++i)
            if (items_[i].resting && better(items_[i].pos, kPickReach)) best = {Target::Item, static_cast<int>(i), nullptr};
    for (size_t i = 0; i < seats_.size(); ++i)
        if (!c_.crowd.SeatTaken(static_cast<int>(i)) && better(seats_[i].pos, kSitReach)) best = {Target::Seat, static_cast<int>(i), nullptr};
    for (size_t i = 0; i < actions_.size(); ++i)
        if (Flat(actions_[i].pos, feet) < bestD + 0.7f) {   // doors and switches beat litter on the floor next to them
            const float before = bestD;
            bestD = 1e9f;
            if (better(actions_[i].pos, actions_[i].reach)) {
                best = {Target::Action, static_cast<int>(i), nullptr};
                bestD = std::max(0.0f, bestD - 0.7f);
            } else {
                bestD = before;
            }
        }
    for (size_t i = 0; i < cars_->size(); ++i) {
        const Vehicle& v = *(*cars_)[i];
        const float d = v.DistanceTo(feet) + 0.45f;   // things in front of a vehicle come first
        if (d < 2.2f && d < bestD && std::fabs(v.Position().y - feet.y) < 1.5f) {
            bestD = d;
            best = {Target::Car, static_cast<int>(i), nullptr};
        }
    }
    return best;
}

void Roam::Interact(const Target& t)
{
    if (avatar_.Sitting()) {
        seat_ = -1;
        avatar_.StandUp();
        c_.audio.PlayUi(Sfx::Scrape, 0.25f, 1.3f);
        return;
    }
    switch (t.kind) {
    case Target::Item:
        held_ = t.index;
        items_[static_cast<size_t>(held_)].held = true;
        c_.audio.PlayUi(Sfx::Pickup, 0.6f, 1.2f);
        break;
    case Target::Seat:
        seat_ = t.index;
        avatar_.Sit(seats_[static_cast<size_t>(t.index)]);
        c_.audio.PlayUi(Sfx::Scrape, 0.3f, 0.9f);
        break;
    case Target::Person:
        if (auto* p = dynamic_cast<Pedestrian*>(t.npc)) p->PrepareTalk();
        talkRequest_ = t.npc;
        break;
    case Target::Action: UseAction(AreaAction(actions_[static_cast<size_t>(t.index)])); break;
    case Target::Car: EnterVehicle(*(*cars_)[static_cast<size_t>(t.index)]); break;
    default: break;
    }
}

NPC* Roam::TakeTalkRequest() { return std::exchange(talkRequest_, nullptr); }
bool Roam::CloseMap()
{
    const bool menu = std::exchange(panel_.open, false);
    return std::exchange(bigMap_, false) || menu;
}

// ------------------------------------------------------------- every frame
RoamInput Roam::ReadInput() const
{
    RoamInput in;
    const InputMap& k = c_.keys;
    in.move = {static_cast<float>(k.Down(Action::Right)) - static_cast<float>(k.Down(Action::Left)),
               static_cast<float>(k.Down(Action::Forward)) - static_cast<float>(k.Down(Action::Back))};
    in.jump = k.Pressed(Action::Jump);
    in.sprint = k.Down(Action::Sprint);
    in.interact = k.Pressed(Action::Interact);
    in.context = k.Down(Action::Context);
    in.drop = IsKeyPressed(KEY_Q);
    in.map = IsKeyPressed(KEY_M);
    in.contextPressed = k.Pressed(Action::Context);
    in.brake = k.Down(Action::Jump);
    in.horn = IsKeyPressed(KEY_H);
    in.lights = IsKeyPressed(KEY_L);
    in.view = IsKeyPressed(KEY_C);
    for (int i = 0; i < 5; ++i)
        if (IsKeyPressed(KEY_ONE + i)) in.choice = i;
    if (IsCursorHidden()) {
        in.look = GetMouseDelta();
        in.throwHeld = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        in.aim = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    }
    return in;
}

void Roam::Update(float dt, const RoamInput& raw, bool talking)
{
    RoamInput in = raw;
    time_ += dt;
    barkCooldown_ = std::max(0.0f, barkCooldown_ - dt);
    hushTimer_ = std::max(0.0f, hushTimer_ - dt);
    energy_ = std::max(0.0f, energy_ - dt);
    UpdateTravel(dt);
    if (panel_.open && in.choice >= 0 && in.choice < static_cast<int>(panel_.choices.size())) {
        const auto pick = panel_.pick;   // a copy: picking may open another page
        pick(in.choice);
    }
    if (in.map && !talking && !panel_.open) bigMap_ = !bigMap_;
    const bool busy = talking || bigMap_ || panel_.open || travelling_;
    if (busy) in = {};

    // Near a vehicle the key gets you in; at a library desk you study; otherwise
    // holding it lets time fly.
    const bool nearCar = !driving_ && target_.kind == Target::Car;
    const bool studying = avatar_.Sitting() && area_->QuietZone(avatar_.Feet());
    const bool fly = in.context && !sport_ && !driving_ && !nearCar && !studying;
    if (in.contextPressed && nearCar) in.interact = true;
    if (in.contextPressed && studying) Study();
    clock_.Update(fly ? dt * 40.0f : dt, c_.settings.dayMinutes);

    area_->Update(dt);
    if (area_->Changes()) solid_ = area_->Colliders();
    actions_ = area_->Actions();
    walls_ = solid_;
    for (const auto& v : *cars_)
        if (v.get() != driving_) v->CollectColliders(walls_);
    if (!sport_ || sport_->View().orbit) camera_.Rotate(in.look, c_.settings.mouseSensitivity, c_.settings.invertY);

    if (sport_) {
        if (!panel_.open && !bigMap_ && !talking) UpdateSport(dt, in);
    } else if (driving_) UpdateDriving(dt, in);
    else UpdateOnFoot(dt, in, busy);
    UpdateParkedVehicles(dt);

    // Everybody else.
    const Vector3 feet = avatar_.Feet();
    c_.crowd.SetPlayerSeat(seat_);
    c_.crowd.SetNight(clock_.Night());
    c_.crowd.Update(dt, Vector3Add(feet, {0, 1.6f, 0}));
    for (const Pedestrian* p : c_.crowd.Walkers())
        if (p->IsWalking()) area_->PersonNear(p->GetPosition());
    UpdateItems(dt);
    if (!driving_) KeepQuiet(false);
    target_ = driving_ || sport_ ? Target{} : FindTarget();
    UpdateSound(dt);
    ApplyLight();
}

void Roam::UpdateOnFoot(float dt, RoamInput in, bool busy)
{
    // Throwing: hold to build power, let go to throw.
    Throwable* item = held_ >= 0 ? &items_[static_cast<size_t>(held_)] : nullptr;
    if (avatar_.Sitting()) in.throwHeld = in.aim = false;
    aiming_ = item && (in.aim || in.throwHeld);
    if (item && in.throwHeld) {
        charging_ = true;
        charge_ = std::min(1.0f, charge_ + dt / kChargeTime);
    } else {
        if (item && charging_ && !busy) {
            item->held = item->resting = false;
            item->thrown = true;
            item->pos = ThrowOrigin();
            item->vel = ThrowVelocity(charge_);
            item->spin = {9.0f, 3.0f, 5.0f};
            item->lying = item->still = 0.0f;
            held_ = -1;
            item = nullptr;
            avatar_.PlayThrow();
            c_.audio.PlayUi(Sfx::Whoosh, 0.4f + 0.4f * charge_, 1.1f);
        }
        charging_ = false;
        charge_ = 0.0f;
    }
    if (item && in.drop) {
        item->held = item->resting = false;
        item->thrown = true;
        item->vel = Vector3Scale(avatar_.Forward(), 0.6f);
        item->lying = item->still = 0.0f;
        held_ = -1;
        item = nullptr;
    }
    avatar_.SetHolding(item != nullptr);
    avatar_.SetCharge(charge_);

    if (in.interact) {
        Interact(target_);
        if (driving_) return;
    } else if (avatar_.Sitting() && (in.move.x != 0.0f || in.move.y != 0.0f || in.jump)) {
        seat_ = -1;   // pushing a movement key also gets you off the bench
        avatar_.StandUp();
    }

    AvatarInput move;
    move.move = in.move;
    move.jump = in.jump;
    move.sprint = in.sprint;
    move.aiming = aiming_;
    move.camYaw = camera_.Yaw();
    move.boost = energy_ > 0.0f ? 1.3f : 1.0f;
    std::vector<BoundingBox> solid = walls_;
    c_.crowd.CollectColliders(solid);
    avatar_.Update(dt, move, solid, area_->Bounds(), [this](float x, float z) { return area_->GroundY(x, z); });

    const Vector3 feet = avatar_.Feet();
    camera_.Update(dt, feet, walls_, area_->GroundY(feet.x, feet.z), CeilingY(), aiming_, c_.settings.fov);
}

void Roam::UpdateSound(float dt)
{
    AudioManager& a = c_.audio;
    a.SetListener(Vector3Add(avatar_.Feet(), {0, 1.6f, 0}), camera_.Forward());
    if (Outdoor()) a.UpdateOutdoors(dt, clock_.Night());
    else a.UpdateAmbience(0.15f, true, false, false);
    if (!driving_ && !sport_ && avatar_.TookStep()) {
        const bool run = avatar_.Speed() > 3.2f;
        a.PlayUi(Sfx::Footstep, run ? 0.55f : 0.36f, 0.9f + 0.15f * std::sin(time_ * 17.0f));
    }
    for (const auto& npc : c_.crowd.All()) {
        if (!npc->IsVisible()) continue;
        const Vector3 at = npc->HeadPosition();
        if (npc->IsSpeaking()) a.Voice(npc->Name(), at, dt, 1.0f);
        else if (npc->Chattering()) a.Voice(npc->Name(), at, dt, 0.45f);
        if (!npc->IsWalking()) continue;
        float& t = npcSteps_[npc.get()];
        t -= dt;
        if (t <= 0.0f) {
            t = 0.42f;
            a.Play(Sfx::Footstep, npc->GetPosition(), 0.6f, 0.85f + 0.1f * std::sin(time_ * 13.0f));
        }
    }
}

void Roam::ApplyLight()
{
    const BoundingBox b = area_->Bounds();
    c_.lighting.SetRoomBounds(b.min, b.max);
    if (!Outdoor()) {
        c_.lighting.SetEnvironment(area_->Light());
        c_.lighting.SetLights(area_->Lights());
        c_.kit.SetNight(0.0f);
        return;
    }
    const float night = clock_.Night();
    c_.lighting.SetEnvironment(clock_.Env());
    c_.kit.SetNight(night);
    std::vector<PointLight> on;
    for (const auto& v : *cars_) v->AddLights(on);   // headlights first
    if (night > 0.02f)
        for (PointLight l : lamps_) {
            l.color = Vector3Scale(l.color, night);
            on.push_back(l);
        }
    c_.lighting.SetLights(on);
}

// ------------------------------------------------------------------ drawing
void Roam::RenderShadows()
{
    shadowOn_ = false;
    const Vector3 dir = clock_.Env().sunDir;
    if (!Outdoor() || !c_.settings.shadows || !shadows_.Ready() || dir.y < 0.04f) return;
    // Look a little ahead of the camera: that's where the shadows are visible.
    const float yaw = camera_.Yaw();
    Vector3 centre = avatar_.Feet();
    centre.x += std::sin(yaw) * kShadowExtent * 0.45f;
    centre.z -= std::cos(yaw) * kShadowExtent * 0.45f;
    shadows_.Begin(centre, dir, kShadowExtent);
    rlDisableBackfaceCulling();
    c_.renderer.BeginShadowPass(centre, kShadowExtent * 1.5f);
    area_->Draw(c_.kit);
    c_.crowd.Draw(c_.renderer);
    for (const auto& v : *cars_) v->Draw(c_.kit);
    if (sport_) sport_->Draw(c_.renderer);
    else if (!driving_) avatar_.Draw(c_.renderer);
    for (const Throwable& t : items_) DrawThrowable(c_.renderer, t);
    c_.renderer.EndShadowPass();
    rlEnableBackfaceCulling();
    shadows_.End();
    shadowOn_ = true;
}

void Roam::DrawTrajectory() const
{
    if (held_ < 0 || !aiming_) return;
    Throwable ghost = items_[static_cast<size_t>(held_)];
    ghost.held = ghost.resting = false;
    ghost.pos = ThrowOrigin();
    ghost.vel = ThrowVelocity(charge_);
    const ThrowWorld world = Physics();
    std::vector<Impact> hit;
    const Surface glow{nullptr, {1, 1}, 1.0f, 1.2f, 0.0f, false};
    for (int i = 1; i <= 360 && hit.empty() && !ghost.resting; ++i) {
        StepThrowable(ghost, 1.0f / 120.0f, world, hit);
        if (i % 7 == 0 && hit.empty())
            c_.renderer.Draw(Shape::Sphere, xf::Compose(ghost.pos, {0.035f, 0.035f, 0.035f}), {255, 246, 214, 255}, glow);
    }
    if (!hit.empty())
        c_.renderer.Draw(Shape::Sphere, xf::Compose(hit[0].pos, {0.11f, 0.11f, 0.11f}), {255, 150, 90, 255}, glow);
}

void Roam::DrawScene()
{
    const Camera3D& cam = camera_.Camera();
    c_.lighting.SetViewPosition(cam.position);
    BeginMode3D(cam);
    rlDisableBackfaceCulling();   // the shader lights both sides of thin panels
    rlDisableDepthMask();
    if (Outdoor()) sky_.Draw(cam.position, {clock_.SkyTop(), clock_.SkyHorizon(), clock_.SunDir(), clock_.Night(), time_});
    rlEnableDepthMask();

    if (shadowOn_) c_.lighting.SetShadow(shadows_.LightVP(), shadows_.DepthId(), shadows_.Size(), 1.0f);
    else c_.lighting.DisableShadow();
    c_.renderer.BeginView(cam, kViewDistance);
    area_->Draw(c_.kit);
    c_.crowd.Draw(c_.renderer);
    const bool tooClose = Vector3Distance(cam.position, Vector3Add(avatar_.Feet(), {0, 1.6f, 0})) < 0.75f;
    for (const auto& v : *cars_) v->Draw(c_.kit);
    if (sport_) sport_->Draw(c_.renderer);
    else if (driving_ ? !cockpit_ : !tooClose) avatar_.Draw(c_.renderer);
    for (const Throwable& t : items_) DrawThrowable(c_.renderer, t);
    DrawTrajectory();

    rlDisableDepthMask();
    area_->DrawTransparent(c_.kit);
    c_.crowd.DrawTransparent(c_.renderer);
    if (sport_) sport_->DrawTransparent(c_.renderer);
    else if (avatar_.Grounded() && !driving_) avatar_.DrawShadow(c_.renderer);
    for (const auto& v : *cars_) v->DrawTransparent(c_.kit);
    particles_.Draw(c_.renderer);
    rlEnableDepthMask();
    c_.renderer.EndView();
    rlEnableBackfaceCulling();
    EndMode3D();
    c_.lighting.DisableShadow();
}

const char* Roam::Prompt() const
{
    if (sport_) return "";
    if (driving_) return "Get out";
    if (avatar_.Sitting()) return "Stand up";
    switch (target_.kind) {
    case Target::Item: return TextFormat("Pick up %s", items_[static_cast<size_t>(target_.index)].Name());
    case Target::Seat: return "Sit down";
    case Target::Person: return "Talk";
    case Target::Action: return actions_[static_cast<size_t>(target_.index)].prompt.c_str();
    case Target::Car: return TextFormat("Drive the %s", (*cars_)[static_cast<size_t>(target_.index)]->Spec().name);
    default: return "";
    }
}

void Roam::DrawHud(bool inConversation) const
{
    RoamHudState s;
    const InputMap& k = c_.keys;
    const std::string use = k.Label(Action::Interact);
    s.area = area_->Name();
    s.clock = clock_.Text();
    s.bigMap = bigMap_ && !inConversation;
    s.inConversation = inConversation;
    s.map.shapes = &shapes_;
    s.map.pois = &pois_;
    s.map.bounds = area_->Bounds();
    if (!Outdoor()) s.map.ground = {70, 72, 80, 255};
    s.map.player = {avatar_.Feet().x, avatar_.Feet().z};
    s.map.camYaw = camera_.Yaw();
    s.map.bodyYawDeg = avatar_.YawDeg();
    for (const auto& npc : c_.crowd.All())
        if (npc->IsVisible()) s.map.people.push_back({npc->GetPosition().x, npc->GetPosition().z});

    for (const auto& v : *cars_) {
        s.map.vehicles.push_back({v->Position().x, v->YawDeg(), v->Position().z});
        s.map.lengths.push_back(v->Spec().halfLength * 2);
    }
    const bool quiet = panel_.open || travelling_;
    if (const std::string what = Prompt(); !what.empty() && !quiet && !driving_) s.prompt = use + "   " + what;
    if (avatar_.Sitting() && !driving_ && area_->QuietZone(avatar_.Feet())) s.prompt += "      " + k.Label(Action::Context) + "   Study";
    s.panel = panel_;
    s.rupees = wallet_;
    s.energy = energy_;
    s.fade = fade_;
    if (driving_) {
        s.drive.on = true;
        s.drive.name = driving_->Spec().name;
        s.drive.kmh = driving_->SpeedKmh();
        s.drive.damage = driving_->Damage();
        s.drive.broken = driving_->BrokenPanes();
        s.drive.lights = driving_->LightsOn();
        s.drive.repair = repair_;
        s.drive.gear = driving_->Speed() > 0.3f ? 'D' : driving_->Speed() < -0.3f ? 'R' : 'P';
        BoundingBox bay{};
        const Vector3 at = driving_->Position();
        const bool inBay = area_->RepairBay(bay) && at.x > bay.min.x && at.x < bay.max.x && at.z > bay.min.z && at.z < bay.max.z;
        s.drive.status = repair_ > 0.0f ? "Repairing..." : inBay && driving_->NeedsRepair() ? "Stop here to repair" : parked_ ? "Parked" : "";
    }
    // Speech bubbles over the heads of people near you.
    const Camera3D& cam = camera_.Camera();
    for (const Pedestrian* p : c_.crowd.Walkers()) {
        if (!p->HasBubble() || !p->IsVisible() || inConversation || bigMap_) continue;
        const Vector3 head = Vector3Add(p->HeadPosition(), {0, 0.28f, 0});
        const Vector3 to = Vector3Subtract(head, cam.position);
        if (Vector3Length(to) > 16.0f || Vector3DotProduct(to, camera_.Forward()) < 0.5f) continue;
        bool hidden = false;   // not through walls
        const float d = Vector3Length(to);
        for (const BoundingBox& b : solid_) {
            const RayCollision hit = GetRayCollisionBox({cam.position, Vector3Scale(to, 1.0f / d)}, b);
            hidden = hidden || (hit.hit && hit.distance > 0.0f && hit.distance < d - 0.4f);
        }
        if (!hidden) s.bubbles.push_back({GetWorldToScreen(head, cam), p->Name(), p->Bubble()});
    }
    if (sport_) {
        s.playing = true;
        s.sport = sport_->Hud();
        for (const auto& a : sport_->Players()) s.map.people.push_back({a->pos.x, a->pos.z});
    }
    if (!driving_ && !sport_ && !avatar_.Sitting() && (target_.kind == Target::None || target_.kind == Target::Person)) {
        if (const NPC* person = c_.crowd.InFront(avatar_.Feet(), avatar_.Forward(), kNameReach)) {
            s.name = person->Name();
            const auto* ped = dynamic_cast<const Pedestrian*>(person);
            s.role = person->Role() + (ped ? std::string(", ") + ped->PersonalityName() : "");
        }
    }
    if (held_ >= 0) s.held = items_[static_cast<size_t>(held_)].Name();
    s.charge = charge_;
    s.aiming = aiming_;
    s.line = c_.reactions.Current();
    s.help = k.Label(Action::Forward) + " " + k.Label(Action::Left) + " " + k.Label(Action::Back) + " " + k.Label(Action::Right) +
             " move   " + k.Label(Action::Sprint) + " sprint   " + k.Label(Action::Jump) + " jump   " + use + " interact   hold " +
             k.Label(Action::Context) + " time flies   M map   F1 classroom   F2-F7 areas   Esc pause";
    if (driving_)
        s.help = k.Label(Action::Forward) + "/" + k.Label(Action::Back) + " drive, brake, reverse   " + k.Label(Action::Left) + "/" +
                 k.Label(Action::Right) + " steer   " + k.Label(Action::Jump) + " handbrake   H horn   L lights   C camera   " + use + " get out   Esc pause";
    if (stats_) s.debug = TextFormat("%d fps   %d draw calls", GetFPS(), c_.renderer.DrawCalls());
    roamHud_.Draw(s);
}
