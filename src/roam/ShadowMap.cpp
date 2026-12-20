#include "roam/ShadowMap.h"

#include "raymath.h"
#include "rlgl.h"

#include <cmath>

ShadowMap::ShadowMap(int size) : size_(size)
{
    target_.id = rlLoadFramebuffer();
    target_.texture.width = size;
    target_.texture.height = size;
    if (target_.id == 0) return;
    rlEnableFramebuffer(target_.id);
    target_.depth.id = rlLoadTextureDepth(size, size, false);
    target_.depth.width = size;
    target_.depth.height = size;
    target_.depth.format = 19;   // depth component, 24 bit
    target_.depth.mipmaps = 1;
    rlFramebufferAttach(target_.id, target_.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    ready_ = rlFramebufferComplete(target_.id);
    rlDisableFramebuffer();
    if (!ready_) TraceLog(LOG_WARNING, "SHADOWMAP: framebuffer incomplete, shadows disabled");
}

ShadowMap::~ShadowMap()
{
    if (target_.depth.id) rlUnloadTexture(target_.depth.id);
    if (target_.id) rlUnloadFramebuffer(target_.id);
}

void ShadowMap::Begin(Vector3 centre, Vector3 sunDir, float extent)
{
    const Vector3 dir = Vector3Normalize(sunDir);
    const Vector3 up = std::fabs(dir.y) > 0.98f ? Vector3{0, 0, 1} : Vector3{0, 1, 0};

    // Snap the centre to whole shadow-map texels so shadows don't shimmer as you walk.
    const Vector3 look = Vector3Negate(dir);
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(look, up));
    const Vector3 top = Vector3CrossProduct(right, look);
    const float texel = 2.0f * extent / static_cast<float>(size_);
    const float x = std::floor(Vector3DotProduct(centre, right) / texel) * texel;
    const float y = std::floor(Vector3DotProduct(centre, top) / texel) * texel;
    const float z = Vector3DotProduct(centre, look);
    const Vector3 snapped = Vector3Add(Vector3Add(Vector3Scale(right, x), Vector3Scale(top, y)), Vector3Scale(look, z));

    Camera3D sun{};
    sun.position = Vector3Add(snapped, Vector3Scale(dir, 150.0f));
    sun.target = snapped;
    sun.up = up;
    sun.fovy = 2.0f * extent;
    sun.projection = CAMERA_ORTHOGRAPHIC;

    BeginTextureMode(target_);
    rlClearScreenBuffers();
    rlSetClipPlanes(20.0, 320.0);
    BeginMode3D(sun);
    lightVP_ = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
}

void ShadowMap::End()
{
    EndMode3D();
    EndTextureMode();
    rlSetClipPlanes(RL_CULL_DISTANCE_NEAR, RL_CULL_DISTANCE_FAR);
}
