#pragma once
// The sky: a big sphere around the camera with its own shader that paints the
// gradient, sun, moon, stars and drifting clouds.
#include "core/MeshLibrary.h"
#include "raylib.h"

struct SkyParams {
    Vector3 top;
    Vector3 horizon;
    Vector3 sunDir;
    float night;     // 0 day .. 1 night
    float time;      // seconds, moves the clouds
};

class SkyDome {
public:
    explicit SkyDome(const MeshLibrary& meshes);
    ~SkyDome();
    SkyDome(const SkyDome&) = delete;
    SkyDome& operator=(const SkyDome&) = delete;

    // Call inside BeginMode3D, before the world, with depth writing off.
    void Draw(Vector3 eye, const SkyParams& p);

private:
    const MeshLibrary& meshes_;
    Shader shader_{};
    Material material_{};
    int locTop_ = -1, locHorizon_ = -1, locSun_ = -1, locNight_ = -1, locTime_ = -1;
};
