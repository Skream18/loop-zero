#include "actors/Cast.h"

#include "actors/Professor.h"
#include "actors/Students.h"
#include "raymath.h"
#include "world/RoomSpec.h"

Cast::Cast(const TextureBank& textures) : textures_(textures)
{
    Spawn();
}

// Same seeds every time, so every loop plays out identically.
void Cast::Spawn()
{
    npcs_.clear();
    auto prof = std::make_unique<Professor>(textures_);
    professor_ = prof.get();
    npcs_.push_back(std::move(prof));

    // Seats: (row, block, seat). Row 0 is the front row, block 1 the middle block.
    auto sami = std::make_unique<SamiMunir>(room::SeatAnchor(0, 1, 4), textures_);     // front row, of course
    auto abdur = std::make_unique<AbdurRehman>(room::SeatAnchor(1, 1, 2), textures_);
    auto fahad = std::make_unique<FahadAhmed>(room::SeatAnchor(2, 2, 2), textures_);   // aisle seat, near the door
    fahad_ = fahad.get();
    students_[0] = abdur.get();  playables_[0] = abdur.get();
    students_[1] = fahad.get();  playables_[1] = fahad.get();
    students_[2] = sami.get();   playables_[2] = sami.get();
    npcs_.push_back(std::move(sami));
    npcs_.push_back(std::move(abdur));
    npcs_.push_back(std::move(fahad));
}

void Cast::SetSpeaker(const std::string& name)
{
    for (auto& npc : npcs_) npc->SetSpeaking(npc->Name() == name);
}

void Cast::SetLoopMinute(float minute)
{
    for (auto& npc : npcs_) npc->SetLoopMinute(minute);
}

float Cast::DoorOpen() const
{
    return fahad_->DoorOpen();
}

NPC* Cast::TalkTarget(const Camera3D& camera, float maxDistance)
{
    const NPC* seen = LookedAt(camera, maxDistance);
    if (!seen || !seen->CanTalk()) return nullptr;
    for (auto& npc : npcs_)
        if (npc.get() == seen) return npc.get();
    return nullptr;
}

void Cast::StartChatter(float seconds)
{
    for (NPC* s : students_)
        if (!s->Possessed()) s->Chatter(seconds);
}

NPC* Cast::PlayableNpc(int index) const
{
    return (index >= 0 && index < 3) ? students_[index] : nullptr;
}

Playable* Cast::PlayableAt(int index) const
{
    return (index >= 0 && index < 3) ? playables_[index] : nullptr;
}

NPC* Cast::NearestStudent(Vector3 point, float maxDistance, const NPC* exclude)
{
    NPC* best = nullptr;
    float bestD = maxDistance;
    for (NPC* s : students_) {
        if (s == exclude || !s->IsVisible()) continue;
        const float d = Vector2Distance({s->GetPosition().x, s->GetPosition().z}, {point.x, point.z});
        if (d < bestD) {
            bestD = d;
            best = s;
        }
    }
    return best;
}

void Cast::OnMarkerDropped(int)
{
    professor_->DropMarker();
}

void Cast::OnLoopReset(int)
{
    Spawn();
}

void Cast::Update(float dt, Vector3 playerEye)
{
    const Vector3 lecture = professor_->HeadPosition();
    for (auto& npc : npcs_) {
        npc->SetPlayerEye(playerEye);
        npc->SetFocus(lecture);
        npc->Update(dt);
    }
}

void Cast::Draw(Renderer& r) const
{
    for (const auto& npc : npcs_) npc->Draw(r);
}

void Cast::DrawTransparent(Renderer& r) const
{
    for (const auto& npc : npcs_) npc->DrawTransparent(r);
}

void Cast::CollectColliders(std::vector<BoundingBox>& out) const
{
    for (const auto& npc : npcs_) npc->CollectColliders(out);
}

const NPC* Cast::LookedAt(const Camera3D& camera, float maxDistance) const
{
    const Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    const NPC* best = nullptr;
    float bestDot = 0.97f;   // roughly within 14 degrees of the crosshair
    for (const auto& npc : npcs_) {
        if (!npc->IsVisible() || npc->Possessed()) continue;
        const Vector3 chest = Vector3Subtract(npc->HeadPosition(), {0, 0.25f, 0});
        const Vector3 to = Vector3Subtract(chest, camera.position);
        const float dist = Vector3Length(to);
        if (dist > maxDistance) continue;
        const float d = Vector3DotProduct(forward, Vector3Scale(to, 1.0f / dist));
        if (d > bestDot) {
            bestDot = d;
            best = npc.get();
        }
    }
    return best;
}
