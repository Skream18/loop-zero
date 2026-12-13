#include "world/SeatRow.h"

#include "world/RoomSpec.h"

SeatRow::SeatRow(Vector3 position, const std::vector<Fabric>& fabrics, const std::vector<float>& wear,
                 const TextureBank& textures)
    : PlacedObject(position, 0.0f, textures)
{
    seats_.reserve(fabrics.size());
    for (size_t i = 0; i < fabrics.size(); ++i) {
        const Vector3 p{position.x + Spacing * static_cast<float>(i), position.y, position.z};
        seats_.emplace_back(p, 0.0f, fabrics[i], i < wear.size() ? wear[i] : 0.0f, textures);
    }
}

void SeatRow::Draw(Renderer& r) const
{
    for (const Seat& s : seats_) s.Draw(r);

    // Shared steel frame: one long rail with a leg every second seat.
    const float len = Length();
    r.Draw(Shape::Cube, Part({len / 2, 0.33f, 0.05f}, {len + 0.4f, 0.05f, 0.05f}), room::Metal);
    std::vector<float> legs{-0.18f, len + 0.18f};
    for (size_t i = 2; i < seats_.size(); i += 2) legs.push_back((static_cast<float>(i) - 0.5f) * Spacing);
    for (float legX : legs) {
        r.Draw(Shape::Cube, Part({legX, 0.17f, 0.05f}, {0.05f, 0.33f, 0.05f}), room::Metal);
        r.Draw(Shape::Cube, Part({legX, 0.012f, 0.05f}, {0.06f, 0.025f, 0.56f}), room::Metal);
    }
}

void SeatRow::DrawTransparent(Renderer& r) const
{
    for (const Seat& s : seats_) s.DrawTransparent(r);
}

void SeatRow::CollectColliders(std::vector<BoundingBox>& out) const
{
    out.push_back({{position_.x - 0.32f, 0.0f, position_.z - 0.28f},
                   {position_.x + Length() + 0.45f, 1.0f, position_.z + 0.40f}});
}
