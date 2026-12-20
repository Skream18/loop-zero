#include "areas/Area.h"

#include "core/Transform.h"
#include "raymath.h"

#include <cmath>

namespace {

Matrix Frame(Vector3 pos, float yaw) { return xf::Pose(pos, yaw); }

Matrix At(const Matrix& frame, Vector3 c, Vector3 size, Vector3 rot = {0, 0, 0})
{
    return MatrixMultiply(xf::Compose(c, size, rot), frame);
}

Color Shade(Color c, float k)
{
    auto f = [k](unsigned char v) { return static_cast<unsigned char>(Clamp(v * k, 0.0f, 255.0f)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}

float Rand01(int seed, int i)
{
    unsigned int h = static_cast<unsigned int>(seed * 9781 + i * 6271 + 17);
    h = (h ^ (h >> 15)) * 2246822519u;
    h ^= h >> 13;
    return static_cast<float>(h % 10000) / 10000.0f;
}

// A flat disc in XZ (radius 1), UVs = position, for oval fields.
Mesh MakeDisc(int segments)
{
    Mesh m{};
    m.vertexCount = segments * 3;
    m.triangleCount = segments;
    m.vertices = static_cast<float*>(MemAlloc(static_cast<unsigned int>(m.vertexCount * 3 * sizeof(float))));
    m.normals = static_cast<float*>(MemAlloc(static_cast<unsigned int>(m.vertexCount * 3 * sizeof(float))));
    m.texcoords = static_cast<float*>(MemAlloc(static_cast<unsigned int>(m.vertexCount * 2 * sizeof(float))));
    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.0f * PI * i / segments, a1 = 2.0f * PI * (i + 1) / segments;
        const float pts[3][2] = {{0, 0}, {std::cos(a1), std::sin(a1)}, {std::cos(a0), std::sin(a0)}};
        for (int k = 0; k < 3; ++k) {
            const int v = i * 3 + k;
            m.vertices[v * 3 + 0] = pts[k][0];
            m.vertices[v * 3 + 1] = 0.0f;
            m.vertices[v * 3 + 2] = pts[k][1];
            m.normals[v * 3 + 0] = 0;
            m.normals[v * 3 + 1] = 1;
            m.normals[v * 3 + 2] = 0;
            m.texcoords[v * 2 + 0] = pts[k][0] * 0.5f + 0.5f;
            m.texcoords[v * 2 + 1] = pts[k][1] * 0.5f + 0.5f;
        }
    }
    UploadMesh(&m, false);
    return m;
}

} // namespace

AreaKit::AreaKit(Renderer& r, const AreaTextures& t, const TextureBank& tb) : r_(r), t_(t), tb_(tb), disc_(MakeDisc(96)) {}

AreaKit::~AreaKit()
{
    UnloadMesh(disc_);
}

// ---------------------------------------------------------------- primitives
void AreaKit::Box(Vector3 c, Vector3 size, Color col, const Texture2D* tex, Vector2 tile, float yaw)
{
    r_.Draw(Shape::Cube, xf::Compose(c, size, {0, yaw, 0}), col, Surface{tex, tile});
}

void AreaKit::Ground(Vector3 c, Vector2 size, Color col, const Texture2D* tex, Vector2 tile, float yaw)
{
    r_.Draw(Shape::Quad, MatrixMultiply(xf::Compose({0, 0, 0}, {size.x, size.y, 1}, {-90, 0, 0}), Frame(c, yaw)), col,
            Surface{tex, tile, 0.0f, 1.0f, 1.0f, false});
}

void AreaKit::Wall(Vector3 c, Vector2 size, float yaw, Color col, const Texture2D* tex, Vector2 tile)
{
    r_.Draw(Shape::Quad, MatrixMultiply(xf::Compose({0, 0, 0}, {size.x, size.y, 1}), Frame(c, yaw)), col, Surface{tex, tile});
}

void AreaKit::Pole(Vector3 base, float radius, float height, Color c)
{
    r_.Draw(Shape::Cylinder, xf::Compose(base, {radius, height, radius}), c);
}

void AreaKit::Ball(Vector3 c, Vector3 radii, Color col, const Texture2D* tex)
{
    r_.Draw(Shape::Sphere, xf::Compose(c, radii), col, Surface{tex, {1, 1}});
}

void AreaKit::Disc(Vector3 c, float rx, float rz, Color col, const Texture2D* tex, Vector2 tile)
{
    r_.DrawMesh(disc_, xf::Compose(c, {rx, 1, rz}), col, Surface{tex, tile, 0.0f, 1.0f, 1.0f, false});
}

void AreaKit::Shadow(Vector3 c, Vector2 size, unsigned char strength)
{
    r_.Draw(Shape::Quad, xf::Compose({c.x, c.y + 0.02f, c.z}, {size.x, size.y, 1}, {-90, 0, 0}), {0, 0, 0, strength},
            Surface{&tb_.Blob(), {1, 1}, 1.0f, 0.0f});
}

void AreaKit::Glow(Vector3 c, Vector3 size, Color col, float brightness)
{
    r_.Draw(Shape::Cube, xf::Compose(c, size), col, Surface{nullptr, {1, 1}, 1.0f, brightness});
}

// ------------------------------------------------------------------- nature
void AreaKit::Tree(Vector3 base, float h, float spread, int seed, bool bare)
{
    const Color bark{110, 92, 76, 255};
    const float lean = (Rand01(seed, 1) - 0.5f) * 8.0f;
    // Trunk + two main branches.
    r_.Draw(Shape::Cylinder, xf::Compose(base, {0.16f * h / 6, h * 0.55f, 0.16f * h / 6}, {0, 0, lean}), bark,
            Surface{&t_.Bark(), {1, 2}});
    for (int b = 0; b < 2; ++b) {
        const float a = (b ? 35.0f : -30.0f) + lean;
        r_.Draw(Shape::Cylinder,
                xf::Compose({base.x, base.y + h * 0.45f, base.z}, {0.08f * h / 6, h * 0.3f, 0.08f * h / 6},
                            {Rand01(seed, b + 7) * 20 - 10, Rand01(seed, b) * 360, a}),
                bark, Surface{&t_.Bark(), {1, 1}});
    }
    if (bare) return;   // winter trees in some photos
    // Canopy: a cluster of leafy blobs in a few greens.
    const Color greens[3] = {{70, 102, 52, 255}, {92, 120, 60, 255}, {58, 86, 46, 255}};
    const int blobs = 7;
    for (int i = 0; i < blobs; ++i) {
        const float a = Rand01(seed, i) * 2 * PI, d = Rand01(seed, i + 20) * spread * 0.55f;
        const float y = h * (0.62f + Rand01(seed, i + 40) * 0.3f);
        const float rr = spread * (0.38f + Rand01(seed, i + 60) * 0.22f);
        r_.Draw(Shape::Sphere,
                xf::Compose({base.x + std::cos(a) * d, base.y + y, base.z + std::sin(a) * d}, {rr, rr * 0.75f, rr}),
                greens[i % 3], Surface{&t_.Leaves(), {2, 2}});
    }
}

void AreaKit::Hedge(Vector3 c, Vector3 size)
{
    // A trimmed box hedge with rounded top.
    r_.Draw(Shape::Cube, xf::Compose({c.x, c.y + size.y * 0.4f, c.z}, {size.x, size.y * 0.8f, size.z}), {58, 92, 44, 255},
            Surface{&t_.Leaves(), {size.x, 1}});
    r_.Draw(Shape::Sphere, xf::Compose({c.x, c.y + size.y * 0.8f, c.z}, {size.x * 0.5f, size.y * 0.25f, size.z * 0.5f}),
            {66, 100, 48, 255}, Surface{&t_.Leaves(), {size.x, 1}});
}

// ----------------------------------------------------------------- buildings
void AreaKit::Building(Vector3 base, Vector3 size, float yaw, const Texture2D& facade, int bays, int floors, Color roof)
{
    const Matrix f = Frame(base, yaw);
    const float w = size.x, h = size.y, d = size.z;
    const float sideBays = std::max(1.0f, std::round(bays * d / w));
    const Texture2D* lit = night_ > 0.35f ? t_.LitWindows(facade) : nullptr;   // people switch their lights on
    auto wall = [&](Vector3 c, float rotY, float width, float tiles) {
        r_.Draw(Shape::Quad, MatrixMultiply(xf::Compose(c, {width, h, 1}, {0, rotY, 0}), f), WHITE,
                Surface{&facade, {tiles, static_cast<float>(floors)}});
        if (!lit) return;
        const Vector3 out{std::sin(rotY * DEG2RAD) * 0.03f, 0, std::cos(rotY * DEG2RAD) * 0.03f};
        r_.Draw(Shape::Quad, MatrixMultiply(xf::Compose(Vector3Add(c, out), {width, h, 1}, {0, rotY, 0}), f), WHITE,
                Surface{lit, {tiles / 8.0f, floors / 8.0f}, 1.0f, 0.4f + 0.7f * night_, 1.0f, false});
    };
    wall({0, h / 2, d / 2}, 0, w, static_cast<float>(bays));
    wall({0, h / 2, -d / 2}, 180, w, static_cast<float>(bays));
    wall({w / 2, h / 2, 0}, 90, d, sideBays);
    wall({-w / 2, h / 2, 0}, -90, d, sideBays);
    // Roof slab with a parapet, and a water tank / stair room on top.
    r_.Draw(Shape::Cube, At(f, {0, h + 0.15f, 0}, {w + 0.3f, 0.3f, d + 0.3f}), roof);
    r_.Draw(Shape::Cube, At(f, {w * 0.3f, h + 1.4f, -d * 0.15f}, {std::min(6.0f, w * 0.2f), 2.6f, std::min(5.0f, d * 0.4f)}),
            Shade(roof, 1.05f));
}

void AreaKit::Skeleton(Vector3 base, int bx, int bz, int floors, float yaw)
{
    // Unfinished concrete frame: slabs, columns and rebar poking out of the top.
    const Matrix f = Frame(base, yaw);
    const float bay = 5.0f, fh = 3.3f;
    const float w = bx * bay, d = bz * bay;
    const Color concrete{150, 148, 142, 255};
    for (int fl = 0; fl <= floors; ++fl) {
        if (fl > 0) r_.Draw(Shape::Cube, At(f, {0, fl * fh, 0}, {w + 0.6f, 0.28f, d + 0.6f}), concrete,
                            Surface{&t_.Concrete(), {4, 4}});
        if (fl == floors) break;
        for (int i = 0; i <= bx; ++i)
            for (int k = 0; k <= bz; ++k) {
                r_.Draw(Shape::Cube, At(f, {-w / 2 + i * bay, fl * fh + fh / 2, -d / 2 + k * bay}, {0.45f, fh, 0.45f}),
                        Shade(concrete, 0.95f));
            }
        // Some bays already bricked in on the lower floors.
        if (fl < 2)
            for (int i = 0; i < bx; i += 2)
                r_.Draw(Shape::Cube, At(f, {-w / 2 + (i + 0.5f) * bay, fl * fh + fh / 2, d / 2}, {bay - 0.45f, fh, 0.2f}),
                        {128, 124, 118, 255}, Surface{&t_.Stone(), {2, 1}});
    }
    for (int i = 0; i <= bx; ++i)
        for (int k = 0; k <= bz; ++k)
            r_.Draw(Shape::Cube, At(f, {-w / 2 + i * bay, floors * fh + 0.9f, -d / 2 + k * bay}, {0.05f, 1.6f, 0.05f}),
                    {90, 70, 60, 255});
}

// -------------------------------------------------------------------- vehicles
void AreaKit::Car(Vector3 pos, float yaw, Color body)
{
    const Matrix f = Frame(pos, yaw);
    const Color glass{40, 50, 60, 255};
    // Body, bonnet slope and cabin (length along X).
    r_.Draw(Shape::Cube, At(f, {0, 0.55f, 0}, {4.4f, 0.62f, 1.75f}), body);
    r_.Draw(Shape::Sphere, At(f, {0.15f, 0.95f, 0}, {1.35f, 0.42f, 0.82f}),
            Shade(body, 0.98f));
    r_.Draw(Shape::Sphere, At(f, {0.15f, 0.97f, 0}, {1.28f, 0.38f, 0.84f}), glass);
    r_.Draw(Shape::Cube, At(f, {0.15f, 1.2f, 0}, {1.6f, 0.12f, 1.5f}), body);   // roof
    for (float x : {-1.4f, 1.35f})
        for (float z : {-0.82f, 0.82f})
            r_.Draw(Shape::Cylinder, At(f, {x, 0.33f, z - (z > 0 ? 0.12f : -0.12f) * 0}, {0.33f, 0.24f, 0.33f}, {90, 0, 0}),
                    {25, 25, 28, 255});
    // Lights.
    r_.Draw(Shape::Cube, At(f, {2.2f, 0.7f, 0.62f}, {0.04f, 0.12f, 0.3f}), {240, 240, 230, 255});
    r_.Draw(Shape::Cube, At(f, {2.2f, 0.7f, -0.62f}, {0.04f, 0.12f, 0.3f}), {240, 240, 230, 255});
    r_.Draw(Shape::Cube, At(f, {-2.2f, 0.72f, 0.62f}, {0.04f, 0.12f, 0.3f}), {180, 30, 30, 255});
    r_.Draw(Shape::Cube, At(f, {-2.2f, 0.72f, -0.62f}, {0.04f, 0.12f, 0.3f}), {180, 30, 30, 255});
    Shadow(pos, {5.0f, 2.6f}, 140);
}

void AreaKit::Pickup(Vector3 pos, float yaw, Color body)
{
    const Matrix f = Frame(pos, yaw);
    r_.Draw(Shape::Cube, At(f, {0, 0.7f, 0}, {5.0f, 0.7f, 1.85f}), body);
    r_.Draw(Shape::Cube, At(f, {1.0f, 1.4f, 0}, {1.9f, 0.75f, 1.75f}), Shade(body, 0.95f));
    r_.Draw(Shape::Cube, At(f, {1.0f, 1.42f, 0}, {1.7f, 0.5f, 1.78f}), {40, 50, 60, 255});
    r_.Draw(Shape::Cube, At(f, {-1.4f, 1.15f, 0}, {2.2f, 0.2f, 1.85f}), Shade(body, 0.8f));   // bed rim
    for (float x : {-1.6f, 1.6f})
        for (float z : {-0.86f, 0.86f})
            r_.Draw(Shape::Cylinder, At(f, {x, 0.38f, z}, {0.38f, 0.26f, 0.38f}, {90, 0, 0}), {25, 25, 28, 255});
    Shadow(pos, {5.6f, 2.8f}, 140);
}

void AreaKit::Bus(Vector3 pos, float yaw, bool yellow, const Texture2D* dest, const Texture2D* side)
{
    const Matrix f = Frame(pos, yaw);
    const Color body = yellow ? Color{226, 180, 40, 255} : Color{236, 236, 230, 255};
    const Color stripe{40, 90, 170, 255}, light{120, 170, 220, 255};
    const float L = 11.0f, W = 2.5f;
    r_.Draw(Shape::Cube, At(f, {0, 1.75f, 0}, {L, 2.7f, W}), body);
    r_.Draw(Shape::Cube, At(f, {0, 3.15f, 0}, {L - 0.3f, 0.12f, W - 0.1f}), Shade(body, 0.92f));   // roof
    // Side windows (dark band) and the blue stripes.
    for (float s : {-1.0f, 1.0f}) {
        r_.Draw(Shape::Cube, At(f, {0.3f, 2.35f, s * (W / 2 + 0.005f)}, {L - 1.6f, 0.95f, 0.02f}), {35, 45, 55, 255});
        if (!yellow) {
            r_.Draw(Shape::Cube, At(f, {0, 1.25f, s * (W / 2 + 0.01f)}, {L - 0.4f, 0.14f, 0.02f}), stripe);
            r_.Draw(Shape::Cube, At(f, {0, 1.05f, s * (W / 2 + 0.01f)}, {L - 0.4f, 0.06f, 0.02f}), light);
            if (side)
                r_.Draw(Shape::Quad, At(f, {-1.0f, 1.62f, s * (W / 2 + 0.02f)}, {2.8f, 0.5f, 1}, {0, s > 0 ? 0.0f : 180.0f, 0}),
                        WHITE, Surface{side});
        }
    }
    // Front: windscreen, destination board, grille, headlights, bumper. Front faces +X.
    r_.Draw(Shape::Cube, At(f, {L / 2 + 0.01f, 2.25f, 0}, {0.03f, 1.3f, W - 0.3f}), {40, 55, 60, 255});
    if (dest)
        r_.Draw(Shape::Quad, At(f, {L / 2 + 0.04f, 3.0f, 0}, {W - 0.6f, 0.38f, 1}, {0, 90, 0}), WHITE,
                Surface{dest, {1, 1}, 0.4f, 1.0f});
    r_.Draw(Shape::Cube, At(f, {L / 2 + 0.02f, 1.05f, 0}, {0.04f, 0.5f, 1.0f}), Shade(body, 0.75f));
    for (float z : {-0.85f, 0.85f})
        r_.Draw(Shape::Sphere, At(f, {L / 2 + 0.03f, 1.15f, z}, {0.04f, 0.13f, 0.18f}), {245, 240, 220, 255});
    r_.Draw(Shape::Cube, At(f, {L / 2 + 0.1f, 0.55f, 0}, {0.2f, 0.3f, W}), Shade(body, 0.9f));
    // Door, wheels, mirror arm.
    r_.Draw(Shape::Cube, At(f, {L / 2 - 1.3f, 1.6f, W / 2 + 0.01f}, {0.9f, 2.2f, 0.02f}), {60, 70, 80, 255});
    for (float x : {-3.4f, 3.3f})
        for (float z : {-1.1f, 1.1f})
            r_.Draw(Shape::Cylinder, At(f, {x, 0.5f, z}, {0.52f, 0.34f, 0.52f}, {90, 0, 0}), {25, 25, 28, 255});
    r_.Draw(Shape::Cube, At(f, {L / 2 + 0.3f, 2.6f, W / 2 + 0.2f}, {0.08f, 0.45f, 0.25f}), {30, 30, 30, 255});
    Shadow(pos, {12.0f, 3.4f}, 150);
}

void AreaKit::Motorbike(Vector3 pos, float yaw, Color body)
{
    const Matrix f = Frame(pos, yaw);
    const Color tyre{20, 20, 22, 255}, metal{150, 150, 155, 255};
    for (float x : {-0.65f, 0.65f})
        r_.Draw(Shape::Cylinder, At(f, {x, 0.32f, -0.05f}, {0.32f, 0.1f, 0.32f}, {90, 0, 0}), tyre);
    r_.Draw(Shape::Cube, At(f, {0, 0.62f, 0}, {0.9f, 0.32f, 0.28f}), body);                 // tank / body
    r_.Draw(Shape::Cube, At(f, {-0.35f, 0.82f, 0}, {0.7f, 0.1f, 0.26f}), {30, 30, 30, 255});  // seat
    r_.Draw(Shape::Cube, At(f, {0.6f, 0.75f, 0}, {0.06f, 0.7f, 0.06f}, {0, 0, -20}), metal);  // fork
    r_.Draw(Shape::Cube, At(f, {0.72f, 1.08f, 0}, {0.06f, 0.05f, 0.7f}), metal);              // handlebar
    r_.Draw(Shape::Sphere, At(f, {0.82f, 0.95f, 0}, {0.08f, 0.08f, 0.1f}), {235, 235, 220, 255});
    Shadow(pos, {1.8f, 0.8f}, 110);
}

// ------------------------------------------------------------------ furniture
void AreaKit::Mast(Vector3 base, float h)
{
    // Tall floodlight tower with a ladder and a frame of lamps on top.
    const Color steel{205, 208, 212, 255};
    r_.Draw(Shape::Cylinder, xf::Compose(base, {0.25f, h, 0.25f}), steel);
    for (float y = 1.0f; y < h - 1.0f; y += 0.45f)
        r_.Draw(Shape::Cube, xf::Compose({base.x + 0.4f, base.y + y, base.z}, {0.02f, 0.02f, 0.45f}), steel);
    r_.Draw(Shape::Cube, xf::Compose({base.x + 0.4f, base.y + h / 2, base.z - 0.22f}, {0.03f, h - 1.0f, 0.03f}), steel);
    r_.Draw(Shape::Cube, xf::Compose({base.x + 0.4f, base.y + h / 2, base.z + 0.22f}, {0.03f, h - 1.0f, 0.03f}), steel);
    r_.Draw(Shape::Cube, xf::Compose({base.x, base.y + h, base.z}, {1.8f, 0.12f, 1.4f}), steel);
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < 2; ++k)
            r_.Draw(Shape::Cube, xf::Compose({base.x - 0.6f + i * 0.4f, base.y + h + 0.45f + k * 0.42f, base.z}, {0.34f, 0.34f, 0.2f}),
                    night_ > 0.05f ? Color{255, 240, 205, 255} : Color{60, 62, 66, 255},
                    Surface{nullptr, {1, 1}, night_, 3.0f});
}

void AreaKit::StreetLamp(Vector3 base, float yaw)
{
    const Matrix f = Frame(base, yaw);
    r_.Draw(Shape::Cylinder, At(f, {0, 0, 0}, {0.08f, 6.0f, 0.08f}), {120, 124, 128, 255});
    r_.Draw(Shape::Cube, At(f, {0.6f, 6.0f, 0}, {1.3f, 0.08f, 0.08f}), {120, 124, 128, 255});
    r_.Draw(Shape::Cube, At(f, {1.2f, 5.92f, 0}, {0.5f, 0.12f, 0.22f}), {255, 236, 196, 255},
            Surface{nullptr, {1, 1}, night_, 3.0f});
}

void AreaKit::Curb(Vector3 a, Vector3 b)
{
    // Kerb stones painted alternately blue and white, ~0.9 m each.
    const Vector3 d = Vector3Subtract(b, a);
    const float len = Vector3Length(d);
    const int n = std::max(1, static_cast<int>(len / 0.9f));
    const float yaw = std::atan2(-d.z, d.x) * RAD2DEG;
    for (int i = 0; i < n; ++i) {
        const Vector3 c = Vector3Add(a, Vector3Scale(d, (i + 0.5f) / n));
        r_.Draw(Shape::Cube, xf::Compose({c.x, 0.15f, c.z}, {len / n - 0.02f, 0.3f, 0.22f}, {0, yaw, 0}),
                (i % 2) ? Color{240, 240, 236, 255} : Color{36, 66, 140, 255});
    }
}

void AreaKit::Bench(Vector3 pos, float yaw, Color c, float length)
{
    // Painted metal bench (sports complex): slatted seat on two frames.
    const Matrix f = Frame(pos, yaw);
    for (int i = 0; i < 3; ++i)
        r_.Draw(Shape::Cube, At(f, {0, 0.45f, -0.15f + i * 0.15f}, {length, 0.04f, 0.1f}), c);
    for (float x : {-length / 2 + 0.1f, length / 2 - 0.1f}) {
        r_.Draw(Shape::Cube, At(f, {x, 0.22f, -0.18f}, {0.05f, 0.45f, 0.05f}), c);
        r_.Draw(Shape::Cube, At(f, {x, 0.22f, 0.18f}, {0.05f, 0.45f, 0.05f}), c);
    }
    Shadow(pos, {length + 0.4f, 0.9f}, 90);
}

void AreaKit::ParkBench(Vector3 pos, float yaw, float length)
{
    const Matrix f = Frame(pos, yaw);
    const Color wood{88, 62, 46, 255}, leg{120, 124, 128, 255};
    r_.Draw(Shape::Cube, At(f, {0, 0.46f, 0}, {length, 0.08f, 0.42f}), wood, Surface{&tb_.Wood(), {2, 1}});
    for (float x : {-length / 2 + 0.25f, length / 2 - 0.25f})
        r_.Draw(Shape::Cube, At(f, {x, 0.21f, 0}, {0.08f, 0.42f, 0.36f}), leg);
    Shadow(pos, {length + 0.3f, 0.8f}, 90);
}

void AreaKit::Fence(Vector3 a, Vector3 b, float h, Color post)
{
    const Vector3 d = Vector3Subtract(b, a);
    const float len = Vector3Length(d);
    const float yaw = std::atan2(-d.z, d.x) * RAD2DEG;
    const Vector3 mid = Vector3Lerp(a, b, 0.5f);
    r_.Draw(Shape::Quad, xf::Compose({mid.x, h / 2, mid.z}, {len, h, 1}, {0, yaw, 0}), WHITE,
            Surface{&t_.ChainLink(), {len / 1.2f, h / 1.2f}, 0.0f, 1.0f, 1.0f, false});
    const int n = std::max(1, static_cast<int>(len / 3.0f));
    for (int i = 0; i <= n; ++i) {
        const Vector3 p = Vector3Lerp(a, b, static_cast<float>(i) / n);
        r_.Draw(Shape::Cylinder, xf::Compose({p.x, 0, p.z}, {0.05f, h, 0.05f}), post);
    }
    r_.Draw(Shape::Cube, xf::Compose({mid.x, h, mid.z}, {len, 0.05f, 0.05f}, {0, yaw, 0}), post);
}

void AreaKit::Bin(Vector3 pos)
{
    r_.Draw(Shape::Cylinder, xf::Compose(pos, {0.24f, 0.75f, 0.24f}), {170, 172, 176, 255});
    r_.Draw(Shape::Cylinder, xf::Compose({pos.x, pos.y + 0.75f, pos.z}, {0.25f, 0.04f, 0.25f}), {140, 142, 146, 255});
    r_.Draw(Shape::Cube, xf::Compose({pos.x + 0.3f, pos.y + 0.5f, pos.z}, {0.04f, 1.0f, 0.04f}), {150, 152, 156, 255});
}

void AreaKit::Pot(Vector3 pos)
{
    r_.Draw(Shape::Cylinder, xf::Compose(pos, {0.32f, 0.55f, 0.32f}), {196, 104, 60, 255});
    r_.Draw(Shape::Cylinder, xf::Compose({pos.x, pos.y + 0.5f, pos.z}, {0.36f, 0.08f, 0.36f}), {184, 96, 56, 255});
    r_.Draw(Shape::Sphere, xf::Compose({pos.x, pos.y + 0.62f, pos.z}, {0.26f, 0.12f, 0.26f}), {90, 70, 50, 255});
}

void AreaKit::AcUnit(Vector3 pos, float yaw)
{
    const Matrix f = Frame(pos, yaw);
    r_.Draw(Shape::Cube, At(f, {0, 0.33f, 0}, {0.85f, 0.65f, 0.32f}), {234, 234, 228, 255});
    r_.Draw(Shape::Cylinder, At(f, {0.12f, 0.33f, 0.165f}, {0.22f, 0.01f, 0.22f}, {90, 0, 0}), {60, 60, 64, 255});
}

void AreaKit::Hoop(Vector3 pos, float yaw)
{
    // Basketball post: white pole, arm, glass backboard, orange ring.
    const Matrix f = Frame(pos, yaw);
    r_.Draw(Shape::Cylinder, At(f, {0, 0, 0}, {0.09f, 3.1f, 0.09f}), {236, 236, 236, 255});
    r_.Draw(Shape::Cube, At(f, {0, 3.0f, 0.55f}, {0.08f, 0.08f, 1.1f}, {-12, 0, 0}), {236, 236, 236, 255});
    r_.Draw(Shape::Cube, At(f, {0, 3.4f, 1.15f}, {1.8f, 1.05f, 0.04f}), {200, 220, 225, 255});
    r_.Draw(Shape::Cube, At(f, {0, 3.3f, 1.13f}, {0.6f, 0.45f, 0.05f}), {240, 240, 240, 255});
    for (int i = 0; i < 12; ++i) {
        const float a = i * 30.0f * DEG2RAD;
        r_.Draw(Shape::Cube, At(f, {std::cos(a) * 0.23f, 3.05f, 1.42f + std::sin(a) * 0.23f}, {0.07f, 0.02f, 0.02f},
                                {0, -i * 30.0f + 90, 0}),
                {220, 100, 30, 255});
    }
}

void AreaKit::Person(Vector3 pos, float yaw, Color top, Color bottom)
{
    // A simple standing figure for the background (shalwar kameez proportions).
    const Matrix f = Frame(pos, yaw);
    const Color skin{186, 140, 110, 255};
    r_.Draw(Shape::Cylinder, At(f, {0, 0, 0}, {0.17f, 0.85f, 0.14f}), bottom);
    r_.Draw(Shape::Sphere, At(f, {0, 1.2f, 0}, {0.22f, 0.42f, 0.16f}), top);
    r_.Draw(Shape::Sphere, At(f, {0, 1.68f, 0}, {0.1f, 0.12f, 0.11f}), skin);
    r_.Draw(Shape::Sphere, At(f, {0, 1.74f, 0.01f}, {0.105f, 0.08f, 0.11f}), {30, 26, 24, 255});
    for (float s : {-1.0f, 1.0f})
        r_.Draw(Shape::Cylinder, At(f, {s * 0.24f, 1.5f, 0}, {0.05f, 0.62f, 0.05f}, {0, 0, 180.0f + s * 6}), top);
    Shadow(pos, {0.8f, 0.8f}, 110);
}

void AreaKit::Canopy(Vector3 a, Vector3 b, float depth, Color post, Color roof)
{
    // Car park shed: curved green posts holding a sloped sheet roof.
    const Vector3 d = Vector3Subtract(b, a);
    const float len = Vector3Length(d);
    const float yaw = std::atan2(-d.z, d.x) * RAD2DEG;
    const Matrix f = Frame(a, yaw);
    r_.Draw(Shape::Cube, At(f, {len / 2, 2.85f, depth * 0.45f}, {len, 0.08f, depth}, {-5, 0, 0}), roof,
            Surface{&t_.Roof(), {len / 2, 1}});
    r_.Draw(Shape::Cube, At(f, {len / 2, 2.7f, 0}, {len, 0.12f, 0.12f}), post);
    const int n = std::max(1, static_cast<int>(len / 5.0f));
    for (int i = 0; i <= n; ++i) {
        const float x = len * i / n;
        r_.Draw(Shape::Cylinder, At(f, {x, 0, 0}, {0.08f, 2.7f, 0.08f}), post);
        // The curved arm reaching out under the roof, in three segments.
        for (int k = 0; k < 3; ++k)
            r_.Draw(Shape::Cube, At(f, {x, 2.1f + k * 0.22f, 0.3f + k * 0.6f}, {0.08f, 0.08f, 0.75f}, {-40.0f + k * 22, 0, 0}),
                    post);
    }
}

void AreaKit::Sign(Vector3 c, Vector2 size, float yaw, const Texture2D& tex, float glow)
{
    r_.Draw(Shape::Quad, xf::Compose(c, {size.x, size.y, 1}, {0, yaw, 0}), WHITE, Surface{&tex, {1, 1}, glow, 1.0f});
}

void AreaKit::Flagpole(Vector3 base, const Texture2D& flag)
{
    r_.Draw(Shape::Cylinder, xf::Compose(base, {0.04f, 5.0f, 0.04f}), {200, 200, 205, 255});
    r_.Draw(Shape::Quad, xf::Compose({base.x + 0.9f, base.y + 4.4f, base.z}, {1.8f, 1.2f, 1}), WHITE, Surface{&flag});
}

// ------------------------------------------------------------------------ sky
void Area::DrawSky(AreaKit& kit, Vector3 eye) const
{
    if (!Outdoor()) return;
    const Texture2D& sky = textures_.Sky(SkyTop(), SkyHorizon());
    kit.R().Draw(Shape::Sphere, xf::Compose(eye, {600, 600, 600}), WHITE, Surface{&sky, {1, 1}, 1.0f, 1.0f, 0.0f});
}
