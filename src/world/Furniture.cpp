#include "world/Furniture.h"

#include "world/RoomSpec.h"

// ---------------------------------------------------------------- PlasticChair
PlasticChair::PlasticChair(Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures) {}

void PlasticChair::Draw(Renderer& r) const
{
    const Color plastic{72, 128, 200, 255};
    const Color steel{60, 60, 66, 255};
    r.Draw(Shape::Slab, Part({0, 0.45f, 0.2f}, {0.44f, 0.42f, 0.03f}, {-90, 0, 0}), plastic);
    r.Draw(Shape::Slab, Part({0, 0.60f, 0.22f}, {0.42f, 0.34f, 0.03f}, {10, 0, 0}), plastic);
    for (float x : {-0.19f, 0.19f}) {
        for (float z : {-0.18f, 0.18f}) {
            r.Draw(Shape::Cylinder, Part({x, 0, z}, {0.012f, 0.44f, 0.012f}), steel);
        }
        r.Draw(Shape::Cylinder, Part({x, 0.45f, 0.21f}, {0.012f, 0.2f, 0.012f}, {10, 0, 0}), steel);
        r.Draw(Shape::Cube, Part({x, 0.12f, 0.0f}, {0.02f, 0.02f, 0.36f}), steel);
    }
}

void PlasticChair::DrawTransparent(Renderer& r) const
{
    DrawFloorShadow(r, {0, 0, 0}, {0.7f, 0.7f}, 120);
}

void PlasticChair::CollectColliders(std::vector<BoundingBox>& out) const
{
    out.push_back({{position_.x - 0.3f, 0, position_.z - 0.3f}, {position_.x + 0.3f, 1, position_.z + 0.3f}});
}

// ---------------------------------------------------------------------- Podium
Podium::Podium(Vector3 position, float yawDeg, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures) {}

void Podium::Draw(Renderer& r) const
{
    const Surface wood{&textures_.Wood(), {1, 2}};
    const Color teak{140, 88, 56, 255};
    r.Draw(Shape::Cube, Part({0, 0.5f, 0}, {0.66f, 1.0f, 0.5f}), teak, wood);
    r.Draw(Shape::Cube, Part({0, 0.03f, 0}, {0.72f, 0.06f, 0.56f}), {96, 60, 40, 255}, wood);
    r.Draw(Shape::Cube, Part({0, 1.02f, -0.02f}, {0.74f, 0.04f, 0.6f}, {-6, 0, 0}), {110, 70, 46, 255}, wood);
    // Front decorative panel.
    r.Draw(Shape::Cube, Part({0, 0.55f, 0.255f}, {0.5f, 0.7f, 0.01f}), {118, 74, 48, 255}, wood);

    // Laptop: base, then the lid opened towards the professor (-Z).
    const Color shell{48, 48, 52, 255};
    r.Draw(Shape::Cube, Part({0, 1.06f, -0.02f}, {0.34f, 0.018f, 0.24f}), shell);
    r.Draw(Shape::Cube, Part({0, 1.17f, 0.1f}, {0.34f, 0.22f, 0.012f}, {-12, 0, 0}), shell);
    r.Draw(Shape::Quad, Part({0, 1.17f, 0.093f}, {0.31f, 0.19f, 1}, {-12, 180, 0}), {120, 160, 220, 255},
           Surface{nullptr, {1, 1}, 0.8f, 0.9f});
}

void Podium::DrawTransparent(Renderer& r) const
{
    DrawFloorShadow(r, {0, 0, 0}, {1.1f, 0.9f}, 140);
}

void Podium::CollectColliders(std::vector<BoundingBox>& out) const
{
    out.push_back({{position_.x - 0.4f, 0, position_.z - 0.32f}, {position_.x + 0.4f, 1.2f, position_.z + 0.32f}});
}
