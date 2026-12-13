#pragma once
// Owns the lighting shader and everything it needs: the lamps in the room,
// ambient light, fog and the camera position.
#include "raylib.h"

#include <vector>

struct PointLight {
    Vector3 position;
    Vector3 color;   // linear RGB, can be above 1 for bright lamps
};

class LightingSystem {
public:
    static constexpr int MaxLights = 12;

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
    void SetSurface(float emissive, float glow, Vector2 uvTile);

    // Screen-wide colour grade: 0 = normal, 1 = frozen-time grey.
    void SetFreeze(float amount);
    void SetMood(float brightness);   // Horror mode darkens everything

private:
    Shader shader_{};
    int locViewPos_ = -1, locLightCount_ = -1, locLightPos_ = -1, locLightColor_ = -1;
    int locEmissive_ = -1, locGlow_ = -1, locUvTile_ = -1, locRoomMin_ = -1, locRoomMax_ = -1, locFreeze_ = -1, locMood_ = -1;

    // Cached so we only talk to the GPU when something actually changes.
    float lastEmissive_ = -1.0f, lastGlow_ = -1.0f;
    Vector2 lastTile_{-1.0f, -1.0f};
};
