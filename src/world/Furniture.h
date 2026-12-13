#pragma once
// Free-standing furniture that is not part of a seat row.
#include "world/SceneObject.h"

// The odd blue plastic chair left in the corner (seen in the photos).
class PlasticChair : public PlacedObject {
public:
    PlasticChair(Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;
    void DrawTransparent(Renderer& r) const override;
    void CollectColliders(std::vector<BoundingBox>& out) const override;
};

// The professor's wooden lectern with a laptop on it.
class Podium : public PlacedObject {
public:
    Podium(Vector3 position, float yawDeg, const TextureBank& textures);
    void Draw(Renderer& r) const override;
    void DrawTransparent(Renderer& r) const override;
    void CollectColliders(std::vector<BoundingBox>& out) const override;
};
