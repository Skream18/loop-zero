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
    npcs_.push_back(std::make_unique<SamiMunir>(room::SeatAnchor(0, 1, 4), textures_));    // front row, of course
    npcs_.push_back(std::make_unique<AbdurRehman>(room::SeatAnchor(1, 1, 2), textures_));
    npcs_.push_back(std::make_unique<FahadAhmed>(room::SeatAnchor(2, 2, 2), textures_));   // aisle seat, near the door
}

void Cast::SetSpeaker(const std::string& name)
{
    for (auto& npc : npcs_) npc->SetSpeaking(npc->Name() == name);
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
