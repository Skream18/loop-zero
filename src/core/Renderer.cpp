#include "core/Renderer.h"

#include "rlgl.h"

Renderer::Renderer(const MeshLibrary& meshes, LightingSystem& lighting)
    : meshes_(meshes), lighting_(lighting)
{
    material_ = LoadMaterialDefault();
    material_.shader = lighting_.GetShader();
    // raylib's built-in 1x1 white texture: used when a surface has no texture.
    white_ = Texture2D{rlGetTextureIdDefault(), 1, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
}

Renderer::~Renderer()
{
    // The shader belongs to LightingSystem, so only free the material's map array.
    MemFree(material_.maps);
}

void Renderer::Draw(Shape shape, const Matrix& world, Color tint, const Surface& surface)
{
    DrawMesh(meshes_.Get(shape), world, tint, surface);
}

void Renderer::DrawMesh(const Mesh& mesh, const Matrix& world, Color tint, const Surface& surface)
{
    lighting_.SetSurface(surface.emissive, surface.glow, surface.tile, surface.fog);
    material_.maps[MATERIAL_MAP_DIFFUSE].texture = surface.texture ? *surface.texture : white_;
    material_.maps[MATERIAL_MAP_DIFFUSE].color = tint;
    ::DrawMesh(mesh, material_, world);
}
