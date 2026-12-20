#pragma once
// The one place that actually issues draw calls. Scene objects describe
// WHAT to draw (shape, transform, colour, texture); the Renderer does it.
#include "core/LightingSystem.h"
#include "core/MeshLibrary.h"
#include "raylib.h"

#include <unordered_map>
#include <vector>

struct Surface {
    const Texture2D* texture = nullptr;  // nullptr = plain colour
    Vector2 tile{1.0f, 1.0f};            // texture repeats
    float emissive = 0.0f;               // 0 lit, 1 self-lit
    float glow = 1.0f;                   // brightness when self-lit
    float fog = 1.0f;                    // 0 = ignore haze (the sky itself)
    bool shadow = true;                  // casts a sun shadow
};

class Renderer {
public:
    Renderer(const MeshLibrary& meshes, LightingSystem& lighting);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void Draw(Shape shape, const Matrix& world, Color tint, const Surface& surface = {});
    void DrawMesh(const Mesh& mesh, const Matrix& world, Color tint, const Surface& surface = {});

    // Outdoors: skip everything outside the camera's view or too far away.
    void BeginView(const Camera3D& camera, float maxDistance);
    void EndView() { culling_ = false; }
    // While on, draws only go into the sun's depth map.
    void BeginShadowPass(Vector3 centre, float radius);
    void EndShadowPass() { shadowPass_ = false; }

    Vector3 ViewCentre() const { return viewCentre_; }
    void SetLights(const std::vector<PointLight>& lights) { lighting_.SetLights(lights); }   // per room, indoors

    int DrawCalls() const { return lastDrawCalls_; }
    void NewFrame() { lastDrawCalls_ = drawCalls_; drawCalls_ = 0; }

private:
    struct Sphere { Vector3 centre; float radius; };
    Sphere WorldSphere(const Mesh& mesh, const Matrix& world);
    bool Visible(const Sphere& s) const;

    std::unordered_map<unsigned int, Sphere> meshSpheres_;   // by vertex array id
    bool culling_ = false, shadowPass_ = false;
    Vector4 planes_[6]{};
    Vector3 viewCentre_{};
    float viewRadius_ = 0.0f;
    Material shadowMaterial_{};
    int drawCalls_ = 0, lastDrawCalls_ = 0;

    const MeshLibrary& meshes_;
    LightingSystem& lighting_;
    Material material_{};
    Texture2D white_{};
};
