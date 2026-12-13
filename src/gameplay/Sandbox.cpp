#include "gameplay/Sandbox.h"

#include "actors/Cast.h"
#include "actors/Professor.h"
#include "actors/Students.h"
#include "audio/AudioManager.h"
#include "core/Transform.h"
#include "gameplay/CharacterSwitcher.h"
#include "raymath.h"
#include "world/Classroom.h"
#include "world/Fixtures.h"
#include "world/RoomSpec.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr Vector3 BoardCentre{3.75f, 1.55f, room::MinZ + 0.026f};
constexpr float BoardW = 2.4f, BoardH = 1.2f;

bool IsSami(const World& w)
{
    const NPC* c = w.Controlled();
    return c && c->Name() == "Sami Munir";
}

bool IsFahad(const World& w)
{
    const NPC* c = w.Controlled();
    return c && c->Name() == "Fahad Ahmed";
}

// --------------------------------------------------------------------- props
class MarkerProp : public Prop {
public:
    MarkerProp(Vector3 at) : Prop("marker", at) {}
    bool WritesOnBoard() const override { return true; }
    void Draw(Renderer& r) const override
    {
        if (gone_) return;
        const float s = scale_;
        r.Draw(Shape::Cylinder, xf::Compose(pos_, {0.011f * s, 0.13f * s, 0.011f * s}, {90.0f + spin_, yaw_, 0}), {245, 245, 245, 255});
        r.Draw(Shape::Sphere, xf::Compose(pos_, {0.013f * s, 0.013f * s, 0.013f * s}), {30, 60, 170, 255});
    }
};

class PaperPlane : public Prop {
public:
    PaperPlane(Vector3 at) : Prop("paper plane", at) {}
    void Draw(Renderer& r) const override
    {
        if (gone_) return;
        const Color paper{246, 246, 240, 255};
        // Two thin wings in a shallow V, pointing along the flight direction.
        for (float s : {-1.0f, 1.0f})
            r.Draw(Shape::Cube, xf::Compose(pos_, {0.07f * scale_, 0.004f * scale_, 0.2f * scale_}, {spin_ * 0.1f, yaw_, s * 18.0f}), paper);
    }

protected:
    float Gravity() const override { return 1.6f; }   // it glides
    float Drag() const override { return 0.35f; }
    void OnHitWall(World& w) override
    {
        // With enough chaos, the room stops being solid...
        if (pos_.x < room::MinX + 0.1f && w.chaos.Value() >= 60.0f) {
            gone_ = true;
            w.Learn("plane-through-wall", "A paper plane flew straight THROUGH the window wall. Under enough chaos, the room "
                                          "isn't solid. Whatever holds it is weakening.");
            w.Toast("...the paper plane just went through the wall.");
            w.Emit({EventType::PlaneThroughWall, "plane"});
        }
    }
};

class BrassKey : public Prop {
public:
    BrassKey(Vector3 at) : Prop("tiny brass key", at) {}
    void Draw(Renderer& r) const override
    {
        if (gone_) return;
        const Color brass{205, 165, 70, 255};
        r.Draw(Shape::Cylinder, xf::Compose(pos_, {0.02f, 0.006f, 0.02f}, {90, yaw_, 0}), brass);
        r.Draw(Shape::Cube, xf::Compose(Vector3Add(pos_, {0, 0, 0}), {0.008f, 0.006f, 0.06f}, {0, yaw_, 0}), brass);
    }
};

class PocketNote : public Prop {
public:
    PocketNote(Vector3 at, std::string key, std::string text) : Prop("crumpled note", at), key_(std::move(key)), text_(std::move(text)) {}
    bool CanCarry() const override { return false; }
    std::string Prompt(const World&) const override { return gone_ || flying_ ? "" : "Read the crumpled note"; }
    void Interact(World& w) override
    {
        gone_ = true;
        if (w.audio) w.audio->PlayUi(Sfx::Paper, 0.8f, 1.2f);
        w.Toast(text_);
        w.Learn(key_, text_);
    }
    void Draw(Renderer& r) const override
    {
        if (!gone_) r.Draw(Shape::Sphere, xf::Compose(pos_, {0.035f, 0.03f, 0.04f}, {spin_, 0, 0}), {240, 238, 225, 255});
    }

private:
    std::string key_, text_;
};

// ---------------------------------------------------------------- interactables
// The professor's lectern drawer. The brass key from the clock opens it.
class LecternDrawer : public Interactable {
public:
    Vector3 Anchor() const override { return {-2.1f, 0.75f, room::MinZ + 0.55f}; }
    std::string Prompt(const World& w) const override
    {
        if (open_) return "Read the attendance register again";
        const Prop* held = w.sandbox.Held();
        if (held && held->Name() == "tiny brass key") return "Unlock the lectern drawer with the brass key";
        return "A small locked drawer in the lectern";
    }
    void Interact(World& w) override
    {
        const Prop* held = w.sandbox.Held();
        if (!open_ && !(held && held->Name() == "tiny brass key")) {
            w.Toast("Locked. A tiny keyhole... something small and brass would fit.");
            return;
        }
        open_ = true;
        if (w.audio) w.audio->PlayUi(Sfx::SwitchClick, 0.9f, 0.6f);
        const std::string text = "Inside the drawer: an attendance register. \"OOP, 11:00\" is marked present 4,812 times. "
                                 "A note in the professor's handwriting: \"My last lecture before I retire. If I finish the "
                                 "sentence, it's over. I am not ready.\"";
        w.Toast(text);
        w.Learn("secret-the-professor", "From the lectern drawer: " + text);
    }
    void Draw(Renderer& r) const override
    {
        const Vector3 a = Anchor();
        r.Draw(Shape::Cube, xf::Compose({a.x, a.y, a.z - 0.255f - (open_ ? 0.18f : 0.0f)}, {0.42f, 0.12f, 0.03f}),
               {100, 62, 40, 255});
        r.Draw(Shape::Sphere, xf::Compose({a.x, a.y, a.z - 0.275f - (open_ ? 0.18f : 0.0f)}, {0.012f, 0.012f, 0.012f}),
               {200, 170, 80, 255});
    }

private:
    bool open_ = false;
};

class PaperStack : public Interactable {
public:
    Vector3 Anchor() const override { return {-2.1f, 1.08f, room::MinZ + 0.55f}; }
    std::string Prompt(const World& w) const override
    {
        return w.sandbox.Held() ? "" : "Take a sheet and fold a paper plane";
    }
    void Interact(World& w) override
    {
        w.sandbox.Give(MakePaperPlane(Anchor()));
        if (w.audio) w.audio->PlayUi(Sfx::Paper, 0.8f);
    }
    void Draw(Renderer& r) const override
    {
        const Vector3 a = Anchor();
        r.Draw(Shape::Cube, xf::Compose({a.x + 0.18f, a.y + 0.0f, a.z - 0.05f}, {0.21f, 0.03f, 0.29f}, {-6, 8, 0}),
               {246, 246, 240, 255});
    }
};

class BoardSpot : public Interactable {
public:
    Vector3 Anchor() const override { return BoardCentre; }
    float Reach() const override { return 2.4f; }
    std::string Prompt(const World& w) const override
    {
        const Prop* held = w.sandbox.Held();
        if (held && held->WritesOnBoard()) return "Write on the board";
        return "";
    }
    void Interact(World& w) override { w.wantDrawing = true; }
};

class ClockSpot : public Interactable {
public:
    Vector3 Anchor() const override { return {4.55f, 2.52f, room::MinZ + 0.05f}; }
    float Reach() const override { return 2.5f; }   // it's high on the wall
    std::string Prompt(const World& w) const override
    {
        return w.classroom.Clock().IsBroken() ? "" : "Smash the clock";
    }
    void Interact(World& w) override
    {
        w.classroom.Clock().Break();
        w.chaos.Add(20.0f);
        w.Emit({EventType::ClockBroken, "clock", w.Controlled()});
    }
};

class SwitchboardPanel : public Interactable {
public:
    Vector3 Anchor() const override { return {room::MaxX - 0.02f, 1.35f, 2.35f}; }
    std::string Prompt(const World& w) const override
    {
        return IsFahad(w) ? "Use the switchboard" : "Switchboard (only Fahad knows which switch is which)";
    }
    void Interact(World& w) override
    {
        if (IsFahad(w)) w.wantSwitchMenu = true;
        else w.Toast("A mess of unlabelled switches. Fahad sits by the door: he'd know. (Press 2 to be Fahad.)");
    }
    void Draw(Renderer& r) const override
    {
        const Vector3 a = Anchor();
        r.Draw(Shape::Cube, xf::Compose({a.x - 0.005f, a.y, a.z}, {0.02f, 0.3f, 0.42f}), {236, 234, 226, 255});
        for (int i = 0; i < 4; ++i)
            r.Draw(Shape::Cube, xf::Compose({a.x - 0.02f, a.y + 0.04f, a.z - 0.15f + i * 0.1f}, {0.02f, 0.05f, 0.03f}),
                   {60, 60, 64, 255});
    }
};

// ------------------------------------------------------------------- clues
class FanClue : public Clue {
public:
    FanClue()
        : Clue("fan", "the writing under the ceiling fan blade", "07",
               "Something is written under the fan blade, but it's a blur while it spins. Stop the fans first.",
               {-1.9f, 2.67f, 0.0f}, 3.2f) {}
    bool Readable(const World& w) const override { return w.classroom.FansStopped(); }
};

class ScreenClue : public Clue {
public:
    ScreenClue()
        : Clue("screen", "faint writing on the projector screen", "IT WATCHES FROM THE WALL",
               "Just the slide. Though... is something written underneath? The projector is too bright to tell.",
               {0.4f, 1.75f, room::MinZ + 0.05f}, 4.5f) {}
    bool Readable(const World& w) const override { return !w.classroom.Powered(Power::Projector); }
};

class DeskClue : public Clue {
public:
    DeskClue()
        : Clue("desk", "a scratch on the floor under a bench", "BREAK IT", "A bench sits right on top of whatever this is. Shove it aside.",
               Vector3Add(room::SeatAnchor(5, 0, 2), {0, 0.02f, 0}), 2.6f) {}
    bool Readable(const World& w) const override { return w.classroom.RowMoved(5, 0); }
    void Draw(Renderer& r) const override
    {
        // Scratched into the terrazzo; only noticeable once the bench is gone.
        r.Draw(Shape::Quad, xf::Compose(anchor_, {0.42f, 0.14f, 1}, {-90, 12, 0}), {90, 60, 50, 180},
               Surface{&labelTexture_->Label("BREAK IT"), {1, 1}, 0.0f, 1.0f});
    }
    const TextureBank* labelTexture_ = nullptr;
};

} // namespace

// ============================================================= Clue / Prop base
std::string Clue::Prompt(const World& w) const
{
    if (IsSami(w)) return "Press X to decode";
    return "Tiny writing. (Sami could read it)";
}

void Clue::Interact(World& w)
{
    if (IsSami(w)) w.Toast("Use Sami's Decode (X) while looking at it.");
    else w.Toast("Too small and faint to read. Sami reads anything. (Press 3 to be Sami.)");
}

std::string Prop::Prompt(const World& w) const
{
    if (held_ || gone_ || !CanCarry()) return "";
    return w.sandbox.Held() ? "" : "Pick up the " + name_;
}

void Prop::Interact(World& w)
{
    if (CanCarry()) w.sandbox.Hold(this);
    if (w.audio) w.audio->PlayUi(Sfx::UiClick, 0.5f, 0.8f);
}

void Prop::Launch(Vector3 from, Vector3 velocity)
{
    held_ = false;
    flying_ = true;
    pos_ = from;
    vel_ = velocity;
}

void Prop::Step(float dt, World& w)
{
    if (held_ || !flying_ || gone_) return;
    vel_.y -= Gravity() * w.sandbox.GravityScale() * dt;
    vel_ = Vector3Scale(vel_, 1.0f - std::min(0.9f, Drag() * dt));
    pos_ = Vector3Add(pos_, Vector3Scale(vel_, dt));
    spin_ += 400.0f * dt;
    if (Vector2Length({vel_.x, vel_.z}) > 0.1f) yaw_ = std::atan2(vel_.x, vel_.z) * RAD2DEG;

    // Hit the clock?
    if (!w.classroom.Clock().IsBroken() && Vector3Distance(pos_, w.classroom.Clock().Centre()) < 0.32f) {
        w.classroom.Clock().Break();
        w.chaos.Add(20.0f);
        w.Emit({EventType::ClockBroken, "clock", w.Controlled()});
    }
    // Hit someone?
    if (NPC* s = w.cast.NearestStudent(pos_, 0.35f, w.Controlled())) {
        if (std::fabs(s->HeadPosition().y - pos_.y) < 0.45f) {
            s->Startle(1.5f);
            vel_ = Vector3Scale(vel_, -0.2f);
            w.chaos.Add(8.0f);
            w.Emit({EventType::HitPerson, s->Name(), s});
        }
    }
    // Walls.
    const float r = Radius();
    if (pos_.x < room::MinX + r || pos_.x > room::MaxX - r) {
        OnHitWall(w);
        if (gone_) return;
        vel_.x *= -0.3f;
        pos_.x = Clamp(pos_.x, room::MinX + r, room::MaxX - r);
    }
    if (pos_.z < room::MinZ + r || pos_.z > room::MaxZ - r) {
        vel_.z *= -0.3f;
        pos_.z = Clamp(pos_.z, room::MinZ + r, room::MaxZ - r);
    }
    if (pos_.y > room::Height - r) { vel_.y = -0.2f; pos_.y = room::Height - r; }
    // Desk tops.
    for (const BoundingBox& b : w.classroom.Colliders()) {
        if (vel_.y < 0 && pos_.y < 0.8f && pos_.y > 0.6f && pos_.x > b.min.x && pos_.x < b.max.x && pos_.z > b.min.z &&
            pos_.z < b.max.z) {
            pos_.y = 0.8f;
            vel_ = {0, 0, 0};
            flying_ = false;
            return;
        }
    }
    // Floor.
    if (pos_.y <= r) {
        pos_.y = r;
        if (w.audio && std::fabs(vel_.y) > 0.8f) w.audio->Play(Sfx::MarkerClink, pos_, std::min(1.0f, std::fabs(vel_.y) * 0.15f), 1.3f);
        if (std::fabs(vel_.y) < 1.0f) {
            vel_ = {0, 0, 0};
            flying_ = false;
        } else {
            vel_.y *= -0.3f;
            vel_.x *= 0.5f;
            vel_.z *= 0.5f;
        }
    }
}

// ================================================================== BoardCanvas
BoardCanvas::BoardCanvas()
{
    target_ = LoadRenderTexture(1024, 512);
    SetTextureWrap(target_.texture, TEXTURE_WRAP_REPEAT);   // we sample it with v flipped
    SetTextureFilter(target_.texture, TEXTURE_FILTER_BILINEAR);
}

BoardCanvas::~BoardCanvas()
{
    UnloadRenderTexture(target_);
}

bool BoardCanvas::RayToBoard(Ray ray, Vector2& uv) const
{
    if (std::fabs(ray.direction.z) < 1e-4f) return false;
    const float t = (BoardCentre.z - ray.position.z) / ray.direction.z;
    if (t <= 0) return false;
    const Vector3 p = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    uv = {(p.x - (BoardCentre.x - BoardW / 2)) / BoardW, ((BoardCentre.y + BoardH / 2) - p.y) / BoardH};
    return uv.x >= 0 && uv.x <= 1 && uv.y >= 0 && uv.y <= 1;
}

void BoardCanvas::BeginStroke()
{
    strokes_.push_back({{}, false});
}

void BoardCanvas::AddPoint(Vector2 uv)
{
    if (strokes_.empty()) BeginStroke();
    auto& pts = strokes_.back().points;
    if (!pts.empty() && Vector2Distance(pts.back(), uv) < 0.002f) return;
    pts.push_back(uv);
    dirty_ = true;
}

bool BoardCanvas::HasOldInk() const
{
    return std::any_of(strokes_.begin(), strokes_.end(), [](const Stroke& s) { return s.old; });
}

void BoardCanvas::OnLoopReset()
{
    for (Stroke& s : strokes_) s.old = true;
    dirty_ = true;
}

void BoardCanvas::Redraw()
{
    if (!dirty_) return;
    dirty_ = false;
    BeginTextureMode(target_);
    ClearBackground(BLANK);
    for (const Stroke& s : strokes_) {
        const Color ink = s.old ? Color{40, 60, 150, 70} : Color{25, 45, 160, 255};
        for (size_t i = 1; i < s.points.size(); ++i) {
            const Vector2 a{s.points[i - 1].x * 1024, s.points[i - 1].y * 512};
            const Vector2 b{s.points[i].x * 1024, s.points[i].y * 512};
            DrawLineEx(a, b, 5.0f, ink);
            DrawCircleV(b, 2.5f, ink);
        }
    }
    EndTextureMode();
}

void BoardCanvas::DrawOnBoard(Renderer& r) const
{
    if (strokes_.empty()) return;
    r.Draw(Shape::Quad, xf::Compose(BoardCentre, {BoardW, BoardH, 1}), WHITE,
           Surface{&target_.texture, {1, -1}, 0.0f, 1.0f});
}

// ====================================================================== Sandbox
Sandbox::Sandbox(const TextureBank& textures) : textures_(textures), board_(std::make_unique<BoardCanvas>())
{
    Build();
}

Sandbox::~Sandbox() = default;

void Sandbox::Build()
{
    fixed_.clear();
    props_.clear();
    held_ = nullptr;
    dust_.clear();
    fixed_.push_back(std::make_unique<PaperStack>());
    fixed_.push_back(std::make_unique<LecternDrawer>());
    // Whatever the Constructor power kept comes back with you.
    for (auto& k : kept_) {
        k->SetHeld(false);
        props_.push_back(std::move(k));
    }
    kept_.clear();
    if (!props_.empty()) Hold(props_.back().get());
    fixed_.push_back(std::make_unique<BoardSpot>());
    fixed_.push_back(std::make_unique<ClockSpot>());
    fixed_.push_back(std::make_unique<SwitchboardPanel>());
    fixed_.push_back(std::make_unique<FanClue>());
    fixed_.push_back(std::make_unique<ScreenClue>());
    auto desk = std::make_unique<DeskClue>();
    desk->labelTexture_ = &textures_;
    fixed_.push_back(std::move(desk));
}

void Sandbox::OnLoopReset(int)
{
    board_->OnLoopReset();   // your writing comes back, faintly
    Build();                 // everything else is exactly as it was at 11:00
}

void Sandbox::Hold(Prop* prop)
{
    held_ = prop;
    prop->SetHeld(true);
}

void Sandbox::Give(std::unique_ptr<Prop> prop)
{
    if (held_) held_->SetHeld(false);
    prop->SetScale(propScale_);
    props_.push_back(std::move(prop));
    Hold(props_.back().get());
}

void Sandbox::Spawn(std::unique_ptr<Prop> prop)
{
    prop->SetScale(propScale_);
    props_.push_back(std::move(prop));
}

void Sandbox::Drop(World& world)
{
    if (!held_) return;
    held_->Launch(Vector3Add(world.Eye(), Vector3Scale(world.Forward(), 0.4f)), {0, 0, 0});
    held_ = nullptr;
}

void Sandbox::Throw(World& world)
{
    if (!held_) return;
    const Vector3 f = world.Forward();
    held_->Launch(Vector3Add(world.Eye(), Vector3Scale(f, 0.4f)), Vector3Add(Vector3Scale(f, 9.0f), {0, 1.2f, 0}));
    held_ = nullptr;
    world.chaos.Add(5.0f);
    world.Emit({EventType::Throw, "prop", world.Controlled()});
}

void Sandbox::Whirl()
{
    for (auto& p : props_) {
        if (p->Held()) continue;
        p->Kick({std::sin(clock_ + p->Anchor().x) * 2.0f, 5.0f, std::cos(clock_ + p->Anchor().z) * 2.0f});
    }
}

void Sandbox::KeepHeld()
{
    if (!held_) return;
    for (auto it = props_.begin(); it != props_.end(); ++it) {
        if (it->get() == held_) {
            kept_.push_back(std::move(*it));
            props_.erase(it);
            break;
        }
    }
    // Keep holding it until the reset; it now lives in kept_.
}

void Sandbox::AddDust(Vector3 at, float seconds)
{
    dust_.push_back({at, seconds});
}

void Sandbox::Update(float dt, World& world)
{
    clock_ += dt;
    for (auto& d : dust_) d.time -= dt;
    dust_.erase(std::remove_if(dust_.begin(), dust_.end(), [](const Dust& d) { return d.time <= 0; }), dust_.end());

    // The held prop floats in front of you, a little to the right.
    if (held_) {
        const Vector3 f = world.Forward();
        const Vector3 right = Vector3Normalize(Vector3CrossProduct(f, {0, 1, 0}));
        const Vector3 at = Vector3Add(Vector3Add(world.Eye(), Vector3Scale(f, 0.5f)), Vector3Add(Vector3Scale(right, 0.22f), {0, -0.2f, 0}));
        held_->PlaceInHand(at, std::atan2(f.x, f.z) * RAD2DEG);
    }
    for (auto& p : props_) p->Step(dt * 1.0f, world);
    for (auto& k : kept_) k->Step(dt, world);
    board_->Redraw();
}

void Sandbox::Draw(Renderer& r) const
{
    for (const auto& i : fixed_) i->Draw(r);
    for (const auto& p : props_) p->Draw(r);
    for (const auto& k : kept_) k->Draw(r);
}

void Sandbox::DrawTransparent(Renderer& r) const
{
    board_->DrawOnBoard(r);
    // Cartoon fight cloud: puffs orbiting the scuffle.
    for (const Dust& d : dust_) {
        for (int i = 0; i < 14; ++i) {
            const float a = clock_ * 6.0f + i * 0.9f;
            const float rad = 0.35f + 0.15f * std::sin(clock_ * 9.0f + i);
            const Vector3 p{d.at.x + std::cos(a) * rad, d.at.y + 0.3f * std::sin(a * 1.7f + i), d.at.z + std::sin(a) * rad};
            const float s = 0.16f + 0.06f * std::sin(clock_ * 7.0f + i);
            r.Draw(Shape::Sphere, xf::Compose(p, {s, s, s}), {225, 215, 195, 190});
        }
    }
}

Interactable* Sandbox::Target(const World& world)
{
    const Vector3 eye = world.Eye(), f = world.Forward();
    Interactable* best = nullptr;
    float bestDot = 0.965f;
    auto consider = [&](Interactable* it) {
        const Vector3 to = Vector3Subtract(it->Anchor(), eye);
        const float dist = Vector3Length(to);
        if (dist > it->Reach() || dist < 0.01f) return;
        const float d = Vector3DotProduct(f, Vector3Scale(to, 1.0f / dist));
        if (d > bestDot && !it->Prompt(world).empty()) {
            bestDot = d;
            best = it;
        }
    };
    for (auto& p : props_)
        if (!p->Held() && !p->Gone()) consider(p.get());
    for (auto& i : fixed_) consider(i.get());
    return best;
}

Clue* Sandbox::ClueInView(const World& world)
{
    const Vector3 eye = world.Eye(), f = world.Forward();
    Clue* best = nullptr;
    float bestDot = 0.95f;
    for (auto& i : fixed_) {
        Clue* c = dynamic_cast<Clue*>(i.get());
        if (!c) continue;
        const Vector3 to = Vector3Subtract(c->Anchor(), eye);
        const float dist = Vector3Length(to);
        if (dist > c->Reach()) continue;
        const float d = Vector3DotProduct(f, Vector3Scale(to, 1.0f / dist));
        if (d > bestDot) {
            bestDot = d;
            best = c;
        }
    }
    return best;
}

// --------------------------------------------------------------------- factories
std::unique_ptr<Prop> MakeSpareMarker() { return std::make_unique<MarkerProp>(Vector3{0, 1, 0}); }
std::unique_ptr<Prop> MakeBrassKey(Vector3 at)
{
    auto k = std::make_unique<BrassKey>(at);
    k->Launch(at, {0.3f, 0.5f, 0.8f});
    return k;
}
std::unique_ptr<Prop> MakePocketNote(Vector3 at, const std::string& key, const std::string& text)
{
    auto n = std::make_unique<PocketNote>(at, key, text);
    n->Launch(at, {0.6f, 1.5f, 0.4f});
    return n;
}
std::unique_ptr<Prop> MakePaperPlane(Vector3 at) { return std::make_unique<PaperPlane>(at); }
