#pragma once
// Everyone in the room. Owns the NPCs and is the only thing Game talks to.
#include "actors/NPC.h"

#include <memory>
#include <vector>

class Cast {
public:
    explicit Cast(const TextureBank& textures);

    void Update(float dt, Vector3 playerEye);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;
    void CollectColliders(std::vector<BoundingBox>& out) const;

    // The character the player is looking at (for the name tag), or nullptr.
    const NPC* LookedAt(const Camera3D& camera, float maxDistance) const;

private:
    std::vector<std::unique_ptr<NPC>> npcs_;
    NPC* professor_ = nullptr;
};
