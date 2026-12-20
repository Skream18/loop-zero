#include "core/Renderer.h"

#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

Renderer::Renderer(const MeshLibrary& meshes, LightingSystem& lighting)
    : meshes_(meshes), lighting_(lighting)
{
    material_ = LoadMaterialDefault();
    shadowMaterial_ = LoadMaterialDefault();
    material_.shader = lighting_.GetShader();
    // raylib's built-in 1x1 white texture: used when a surface has no texture.
    white_ = Texture2D{rlGetTextureIdDefault(), 1, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}

Renderer::~Renderer()
{
    // The shader belongs to LightingSystem, so only free the material's map array.
    MemFree(material_.maps);
    MemFree(shadowMaterial_.maps);
}

void Renderer::Draw(Shape shape, const Matrix& world, Color tint, const Surface& surface)
{
    DrawMesh(meshes_.Get(shape), world, tint, surface);
}

void Renderer::DrawMesh(const Mesh& mesh, const Matrix& world, Color tint, const Surface& surface)
{
    if (culling_ || shadowPass_) {
        if (shadowPass_ && (!surface.shadow || tint.a < 250)) return;
        if (!Visible(WorldSphere(mesh, world))) return;
    }
    ++drawCalls_;
    if (shadowPass_) {
        ::DrawMesh(mesh, shadowMaterial_, world);
        return;
    }
    lighting_.SetSurface(surface.emissive, surface.glow, surface.tile, surface.fog);
    material_.maps[MATERIAL_MAP_DIFFUSE].texture = surface.texture ? *surface.texture : white_;
    material_.maps[MATERIAL_MAP_DIFFUSE].color = tint;
    ::DrawMesh(mesh, material_, world);
}

// --------------------------------------------------------------- visibility
Renderer::Sphere Renderer::WorldSphere(const Mesh& mesh, const Matrix& m)
{
    auto it = meshSpheres_.find(mesh.vaoId);
    if (it == meshSpheres_.end()) {
        const BoundingBox b = GetMeshBoundingBox(mesh);
        it = meshSpheres_.emplace(mesh.vaoId, Sphere{Vector3Scale(Vector3Add(b.min, b.max), 0.5f), Vector3Distance(b.min, b.max) * 0.5f}).first;
    }
    const float sx = m.m0 * m.m0 + m.m1 * m.m1 + m.m2 * m.m2, sy = m.m4 * m.m4 + m.m5 * m.m5 + m.m6 * m.m6,
                sz = m.m8 * m.m8 + m.m9 * m.m9 + m.m10 * m.m10;
    return {Vector3Transform(it->second.centre, m), it->second.radius * std::sqrt(std::max({sx, sy, sz}))};
}

bool Renderer::Visible(const Sphere& s) const
{
    if (Vector3Distance(s.centre, viewCentre_) - s.radius > viewRadius_) return false;
    if (shadowPass_) return s.radius > 0.07f;   // tiny parts make no visible shadow
    if (s.radius < Vector3Distance(s.centre, viewCentre_) * 0.0022f) return false;   // smaller than a pixel or two
    for (const Vector4& p : planes_)
        if (p.x * s.centre.x + p.y * s.centre.y + p.z * s.centre.z + p.w < -s.radius) return false;
    return true;
}

void Renderer::BeginView(const Camera3D& camera, float maxDistance)
{
    culling_ = true;
    viewCentre_ = camera.position;
    viewRadius_ = maxDistance;
    // The six planes of the view pyramid, read off the combined matrix.
    const Matrix m = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    const Vector4 r0{m.m0, m.m4, m.m8, m.m12}, r1{m.m1, m.m5, m.m9, m.m13}, r2{m.m2, m.m6, m.m10, m.m14}, r3{m.m3, m.m7, m.m11, m.m15};
    const Vector4 rows[3] = {r0, r1, r2};
    for (int i = 0; i < 3; ++i)
        for (int s = 0; s < 2; ++s) {
            const float k = s ? -1.0f : 1.0f;
            Vector4 p{r3.x + k * rows[i].x, r3.y + k * rows[i].y, r3.z + k * rows[i].z, r3.w + k * rows[i].w};
            const float len = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
            planes_[i * 2 + s] = {p.x / len, p.y / len, p.z / len, p.w / len};
        }
}

void Renderer::BeginShadowPass(Vector3 centre, float radius)
{
    shadowPass_ = true;
    viewCentre_ = centre;
    viewRadius_ = radius;
}
