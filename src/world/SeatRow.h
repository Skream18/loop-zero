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
    void Update(float dt) override;

    // Abdur can shove a whole bench; it scrapes along the floor.
    void Shove(Vector3 direction);
    bool Moved() const { return moved_; }
    void ResetPlace();
    Vector3 Centre() const { return {position_.x + Length() / 2, 0, position_.z}; }

private:
    Vector3 home_{};
    Vector3 pending_{0, 0, 0};   // distance still to slide
    bool moved_ = false;
    float Length() const { return Spacing * static_cast<float>(seats_.size() - 1); }

    std::vector<Seat> seats_;
};
