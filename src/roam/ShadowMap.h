#pragma once
// A depth picture of the world seen from the sun. The lit shader compares each
// pixel with it to decide whether the sun reaches that point.
#include "raylib.h"

class ShadowMap {
public:
    explicit ShadowMap(int size = 2048);
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    bool Ready() const { return ready_; }
    int Size() const { return size_; }
    unsigned int DepthId() const { return target_.depth.id; }
    Matrix LightVP() const { return lightVP_; }

    // Everything drawn between Begin and End becomes a shadow caster.
    // Covers a square 2 * extent metres wide around centre.
    void Begin(Vector3 centre, Vector3 sunDir, float extent);
    void End();

private:
    int size_;
    bool ready_ = false;
    RenderTexture2D target_{};
    Matrix lightVP_{};
};
