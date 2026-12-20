#pragma once
// Owns the lighting shader and everything it needs: the lamps in the room,
// ambient light, fog and the camera position.
#include "raylib.h"

#include <vector>

struct PointLight {
    Vector3 position;
    Vector3 color;   // linear RGB, can be above 1 for bright lamps
    float range = 0.0f;   // > 0: outdoor lamp that fades out at this distance
};

// The light of a place: sun, sky bounce, haze, and how much corner shading.
struct Environment {
    Vector3 sunDir{0, 1, 0};
    Vector3 sunColor{0, 0, 0};
    Vector3 ambientSky{0.105f, 0.100f, 0.092f};
    Vector3 ambientGround{0.115f, 0.108f, 0.098f};
    Vector3 fogColor{0.045f, 0.042f, 0.038f};
    float fogDensity = 0.0012f;
    float ao = 1.0f;

    static Environment Classroom() { return {}; }
};

class LightingSystem {
public:
    static constexpr int MaxLights = 16;

    LightingSystem();
    ~LightingSystem();
    LightingSystem(const LightingSystem&) = delete;
    LightingSystem& operator=(const LightingSystem&) = delete;

    Shader GetShader() const { return shader_; }

    void SetLights(const std::vector<PointLight>& lights);
    void SetViewPosition(Vector3 eye);
    void SetRoomBounds(Vector3 min, Vector3 max);

    // Per-surface settings, changed between draw calls.
    //  emissive: 0 = lit normally, 1 = glows by itself (lamps, screens)
    //  glow:     brightness of the glowing part
    //  uvTile:   how many times the texture repeats
    void SetSurface(float emissive, float glow, Vector2 uvTile, float fogScale = 1.0f);
    void SetEnvironment(const Environment& env);

    // Sun shadows: the depth map drawn by ShadowMap. Call inside BeginMode3D.
    void SetShadow(const Matrix& lightVP, unsigned int depthId, int mapSize, float strength);
    void DisableShadow();

    // Screen-wide colour grade: 0 = normal, 1 = frozen-time grey.
    void SetFreeze(float amount);
    void SetMood(float brightness);   // Horror mode darkens everything

private:
    Shader shader_{};
    int locViewPos_ = -1, locLightCount_ = -1, locLightPos_ = -1, locLightColor_ = -1;
    int locEmissive_ = -1, locGlow_ = -1, locUvTile_ = -1, locRoomMin_ = -1, locRoomMax_ = -1, locFreeze_ = -1, locMood_ = -1;
    int locSunDir_ = -1, locSunColor_ = -1, locAmbSky_ = -1, locAmbGround_ = -1, locFogColor_ = -1;
    int locFogDensity_ = -1, locAo_ = -1, locFogScale_ = -1;
    int locLightRange_ = -1, locShadowMap_ = -1, locLightVP_ = -1, locShadowOn_ = -1, locShadowTexel_ = -1;
    float lastFog_ = -1.0f;

    // Cached so we only talk to the GPU when something actually changes.
    float lastEmissive_ = -1.0f, lastGlow_ = -1.0f;
    Vector2 lastTile_{-1.0f, -1.0f};
};
