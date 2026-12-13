#include "world/Room.h"

#include "world/RoomSpec.h"

using namespace room;

namespace {
constexpr float WindowZ[2] = {1.9f, -1.3f};   // two big windows on the left wall
constexpr float WindowY = 2.18f;              // centre height of the windows
constexpr float WindowW = 2.3f;
constexpr float WindowH = 1.15f;
} // namespace

Room::Room(const TextureBank& textures) : textures_(textures) {}

void Room::Draw(Renderer& r) const
{
    const float w = MaxX - MinX, d = MaxZ - MinZ;

    // Floor (terrazzo tiles: each texture holds 2x2 tiles of 60 cm).
    r.Draw(Shape::Quad, xf::Compose({0, 0, 0}, {w, d, 1}, {-90, 0, 0}), {236, 230, 216, 255},
           Surface{&textures_.Terrazzo(), {w / 1.2f, d / 1.2f}});
    // Ceiling.
    r.Draw(Shape::Quad, xf::Compose({0, Height, 0}, {w, d, 1}, {90, 0, 0}), CeilingWhite,
           Surface{&textures_.Plaster(), {4, 3}});

    DrawWalls(r);
    DrawTrim(r);
    DrawWindow(r, WindowZ[0], true);
    DrawWindow(r, WindowZ[1], false);
    DrawDoor(r);
}

void Room::DrawWalls(Renderer& r) const
{
    const Surface plaster{&textures_.Plaster(), {5, 2}};
    const float t = 0.2f;   // wall thickness (walls sit just outside the room)
    const float w = MaxX - MinX, d = MaxZ - MinZ;

    // Front wall (cream).
    r.Draw(Shape::Cube, xf::Compose({0, Height / 2, MinZ - t / 2}, {w + 2 * t, Height, t}), Cream, plaster);
    // Back wall: pale blue up to the ledge, cream above it.
    r.Draw(Shape::Cube, xf::Compose({0, 1.2f, MaxZ + t / 2}, {w + 2 * t, 2.4f, t}), PaleBlue, plaster);
    r.Draw(Shape::Cube, xf::Compose({0, 2.75f, MaxZ + t / 2}, {w + 2 * t, 0.7f, t}), Cream, plaster);
    // Side walls.
    r.Draw(Shape::Cube, xf::Compose({MinX - t / 2, Height / 2, 0}, {t, Height, d}), Cream, plaster);
    r.Draw(Shape::Cube, xf::Compose({MaxX + t / 2, Height / 2, 0}, {t, Height, d}), Cream, plaster);
}

void Room::DrawTrim(Renderer& r) const
{
    const float w = MaxX - MinX, d = MaxZ - MinZ;

    // Skirting tiles along the bottom of every wall.
    const float sh = 0.1f, sd = 0.018f;
    r.Draw(Shape::Cube, xf::Compose({0, sh / 2, MinZ + sd / 2}, {w, sh, sd}), Skirting);
    r.Draw(Shape::Cube, xf::Compose({0, sh / 2, MaxZ - sd / 2}, {w, sh, sd}), Skirting);
    r.Draw(Shape::Cube, xf::Compose({MinX + sd / 2, sh / 2, 0}, {sd, sh, d}), Skirting);
    r.Draw(Shape::Cube, xf::Compose({MaxX - sd / 2, sh / 2, 0}, {sd, sh, d}), Skirting);

    // White bulkhead beam running round the top of the room.
    const float bh = 0.26f, bd = 0.2f, by = Height - bh / 2;
    r.Draw(Shape::Cube, xf::Compose({0, by, MinZ + bd / 2}, {w, bh, bd}), TrimWhite);
    r.Draw(Shape::Cube, xf::Compose({0, by, MaxZ - bd / 2}, {w, bh, bd}), TrimWhite);
    r.Draw(Shape::Cube, xf::Compose({MinX + bd / 2, by, 0}, {bd, bh, d}), TrimWhite);
    r.Draw(Shape::Cube, xf::Compose({MaxX - bd / 2, by, 0}, {bd, bh, d}), TrimWhite);

    // Ledge where the blue paint stops on the back wall.
    r.Draw(Shape::Cube, xf::Compose({0, 2.42f, MaxZ - 0.05f}, {w, 0.07f, 0.1f}), TrimWhite);
    // Thin cable conduit along the front wall.
    r.Draw(Shape::Cube, xf::Compose({0, 2.78f, MinZ + 0.03f}, {w, 0.04f, 0.04f}), TrimWhite);
}

// High window with a blue-filmed wire grille (2 x 2 panes in a dark frame).
void Room::DrawWindow(Renderer& r, float z, bool withLedge) const
{
    const float x = MinX + 0.005f;
    // Glass (self-lit a little, it is the brightest thing in the photos).
    r.Draw(Shape::Quad, xf::Compose({x, WindowY, z}, {WindowW, WindowH, 1}, {0, 90, 0}), WHITE,
           Surface{&textures_.Grille(), {2, 2}, 0.6f, 0.85f});

    const float fd = 0.08f, ft = 0.06f, fx = MinX + fd / 2;
    // Outer frame.
    r.Draw(Shape::Cube, xf::Compose({fx, WindowY + WindowH / 2, z}, {fd, ft, WindowW + ft}), FrameBrown);
    r.Draw(Shape::Cube, xf::Compose({fx, WindowY - WindowH / 2, z}, {fd, ft, WindowW + ft}), FrameBrown);
    r.Draw(Shape::Cube, xf::Compose({fx, WindowY, z - WindowW / 2}, {fd, WindowH, ft}), FrameBrown);
    r.Draw(Shape::Cube, xf::Compose({fx, WindowY, z + WindowW / 2}, {fd, WindowH, ft}), FrameBrown);
    // Mullion + transom.
    r.Draw(Shape::Cube, xf::Compose({fx, WindowY, z}, {fd, WindowH, 0.05f}), FrameBrown);
    r.Draw(Shape::Cube, xf::Compose({fx, WindowY, z}, {fd, 0.045f, WindowW}), FrameBrown);
    // Sill.
    r.Draw(Shape::Cube, xf::Compose({MinX + 0.07f, WindowY - WindowH / 2 - 0.04f, z}, {0.14f, 0.03f, WindowW + 0.1f}),
           TrimWhite);
    // The white box-ledge that crosses one of the windows in the photos.
    if (withLedge) {
        r.Draw(Shape::Cube, xf::Compose({MinX + 0.15f, WindowY + 0.02f, z - 0.25f}, {0.3f, 0.12f, WindowW + 0.9f}),
               TrimWhite);
    }
}

void Room::DrawDoor(Renderer& r) const
{
    const float z = 3.4f;
    r.Draw(Shape::Cube, xf::Compose({MaxX - 0.03f, 1.1f, z}, {0.06f, 2.2f, 1.12f}), FrameBrown);
    // The dim corridor you see when the door is open.
    r.Draw(Shape::Quad, xf::Compose({MaxX - 0.004f, 1.04f, z}, {0.98f, 2.08f, 1}, {0, -90, 0}), {38, 36, 34, 255});

    // The door leaf swings into the room around its hinge.
    const Matrix hinge = xf::Pose({MaxX - 0.05f, 0.0f, z + 0.49f}, 85.0f * doorOpen_);
    auto leaf = [&](Vector3 c, Vector3 size) { return MatrixMultiply(xf::Compose(c, size), hinge); };
    r.Draw(Shape::Cube, leaf({0, 1.06f, -0.49f}, {0.05f, 2.08f, 0.98f}), {150, 104, 70, 255}, Surface{&textures_.Wood(), {1, 2}});
    r.Draw(Shape::Cube, leaf({-0.05f, 1.0f, -0.87f}, {0.05f, 0.03f, 0.14f}), {180, 180, 175, 255});
    // Small vision panel in the door.
    r.Draw(Shape::Cube, leaf({-0.025f, 1.55f, -0.39f}, {0.01f, 0.5f, 0.18f}), {60, 80, 90, 255});
}

void Room::CollectLights(std::vector<PointLight>& out) const
{
    // Cool daylight leaking in through each window.
    for (float z : WindowZ) out.push_back({{MinX + 0.6f, WindowY, z}, {0.20f, 0.36f, 0.55f}});
}
