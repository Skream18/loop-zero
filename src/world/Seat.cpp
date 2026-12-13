#include "world/Seat.h"

#include "world/RoomSpec.h"

Seat::Seat(Vector3 position, float yawDeg, Fabric fabric, float wear, const TextureBank& textures)
    : PlacedObject(position, yawDeg, textures), fabric_(fabric), color_(FabricColor(fabric, wear)) {}

Color Seat::FabricColor(Fabric fabric, float wear)
{
    Color c = room::SeatGreen;
    if (fabric == Fabric::Yellow) c = room::SeatYellow;
    if (fabric == Fabric::Blue) c = room::SeatBlue;
    // Faded fabric: a little greyer and lighter.
    const float grey = (c.r + c.g + c.b) / 3.0f;
    auto fade = [&](unsigned char v) {
        const float f = v + (grey - v) * 0.35f * wear + 12.0f * wear;
        return static_cast<unsigned char>(f > 255.0f ? 255.0f : f);
    };
    return {fade(c.r), fade(c.g), fade(c.b), 255};
}

void Seat::Draw(Renderer& r) const
{
    const Surface fabric{&textures_.Fabric(), {2, 2}};
    const Surface wood{&textures_.Wood(), {1, 2}};
    const Color metal = room::Metal;

    // Cushion: rounded front edge, lying flat.
    r.Draw(Shape::Slab, Part({0.0f, 0.445f, 0.22f}, {0.48f, 0.47f, 0.09f}, {-90, 0, 0}), color_, fabric);
    // Back rest: the rounded "tombstone" shape, leaning back a little.
    r.Draw(Shape::Slab, Part({0.0f, 0.50f, 0.27f}, {0.50f, 0.58f, 0.085f}, {12, 0, 0}), color_, fabric);

    // Steel bracket under the cushion and the spine holding the back.
    r.Draw(Shape::Cube, Part({0.0f, 0.385f, 0.02f}, {0.30f, 0.03f, 0.36f}), metal);
    r.Draw(Shape::Cube, Part({0.0f, 0.46f, 0.33f}, {0.06f, 0.22f, 0.03f}, {12, 0, 0}), metal);

    // Writing-pad arm on the right side.
    r.Draw(Shape::Cube, Part({0.29f, 0.56f, 0.13f}, {0.035f, 0.33f, 0.035f}), metal);
    r.Draw(Shape::Cube, Part({0.30f, 0.715f, 0.02f}, {0.03f, 0.03f, 0.30f}), metal);
    r.Draw(Shape::Slab, Part({0.27f, 0.745f, 0.19f}, {0.27f, 0.47f, 0.028f}, {-90, -6, 0}), room::PadWood, wood);
}

void Seat::DrawTransparent(Renderer& r) const
{
    DrawFloorShadow(r, {0.05f, 0.0f, 0.05f}, {0.85f, 0.85f}, 150);
}
