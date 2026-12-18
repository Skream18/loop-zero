#pragma once
// The one place that actually issues draw calls. Scene objects describe
// WHAT to draw (shape, transform, colour, texture); the Renderer does it.
#include "core/LightingSystem.h"
#include "core/MeshLibrary.h"
#include "raylib.h"

struct Surface {
    const Texture2D* texture = nullptr;  // nullptr = plain colour
    Vector2 tile{1.0f, 1.0f};            // texture repeats
    float emissive = 0.0f;               // 0 lit, 1 self-lit
    float glow = 1.0f;                   // brightness when self-lit
    float fog = 1.0f;                    // 0 = ignore haze (the sky itself)
};

class Renderer {
public:
    Renderer(const MeshLibrary& meshes, LightingSystem& lighting);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void Draw(Shape shape, const Matrix& world, Color tint, const Surface& surface = {});
    void DrawMesh(const Mesh& mesh, const Matrix& world, Color tint, const Surface& surface = {});

private:
    const MeshLibrary& meshes_;
    LightingSystem& lighting_;
    Material material_{};
    Texture2D white_{};
};
