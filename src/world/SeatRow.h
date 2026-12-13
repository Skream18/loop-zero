#pragma once
// A bench of seats bolted to one steel frame (composition: a SeatRow HAS seats).
#include "world/Seat.h"

#include <vector>

class SeatRow : public PlacedObject {
public:
    static constexpr float Spacing = 0.62f;   // metres between seat centres

    // position = centre of the first (left-most) seat on the floor.
    SeatRow(Vector3 position, const std::vector<Fabric>& fabrics, const std::vector<float>& wear,
            const TextureBank& textures);

    void Draw(Renderer& r) const override;
    void DrawTransparent(Renderer& r) const override;
    void CollectColliders(std::vector<BoundingBox>& out) const override;

private:
    float Length() const { return Spacing * static_cast<float>(seats_.size() - 1); }

    std::vector<Seat> seats_;
};
