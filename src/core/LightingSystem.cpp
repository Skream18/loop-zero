#include "core/LightingSystem.h"

#include "raymath.h"
#include "rlgl.h"

#include <algorithm>

namespace {

constexpr int kShadowSlot = 10;   // texture unit raylib's own materials leave free

const char* kVertexShader = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
out vec3 fragPosition;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec3 fragNormal;
void main() {
    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));
    fragTexCoord = vertexTexCoord;
    fragColor    = vertexColor;
    fragNormal   = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    gl_Position  = mvp * vec4(vertexPosition, 1.0);
}
)";

// Warm ceiling-panel lighting + soft ambient + fake corner shadows + filmic
// tone mapping, to get the dim, moody look of the reference photos.
const char* kFragmentShader = R"(
#version 330
#define MAX_LIGHTS 16
in vec3 fragPosition;
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;
uniform sampler2D texture0;
uniform vec4  colDiffuse;
uniform vec3  viewPos;
uniform int   lightCount;
uniform vec3  lightPos[MAX_LIGHTS];
uniform vec3  lightColor[MAX_LIGHTS];
uniform float lightRange[MAX_LIGHTS];
uniform sampler2D shadowMap;
uniform mat4  lightVP;
uniform float shadowOn;
uniform float shadowTexel;
uniform float emissive;
uniform float glow;
uniform vec2  uvTile;
uniform vec3  roomMin;
uniform vec3  roomMax;
uniform float freeze;
uniform float mood;
uniform vec3  sunDir;
uniform vec3  sunColor;
uniform vec3  ambSky;
uniform vec3  ambGround;
uniform vec3  fogColor;
uniform float fogDensity;
uniform float aoAmount;
uniform float fogScale;
out vec4 finalColor;

vec3 toLinear(vec3 c) { return pow(c, vec3(2.2)); }
vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

// 1 = the sun reaches this point, 0 = something is in the way (soft 3x3 edge).
float sunlight(vec3 pos, vec3 n) {
    if (shadowOn <= 0.0) return 1.0;
    float slope = 1.0 - max(dot(n, sunDir), 0.0);
    vec4 lp = lightVP * vec4(pos + n * (0.03 + 0.10 * slope), 1.0);
    vec3 q = lp.xyz / lp.w * 0.5 + 0.5;
    if (q.x <= 0.0 || q.x >= 1.0 || q.y <= 0.0 || q.y >= 1.0 || q.z >= 1.0) return 1.0;
    float lit = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            lit += (q.z - 0.0004 > texture(shadowMap, q.xy + vec2(x, y) * shadowTexel).r) ? 0.0 : 1.0;
    vec2 edge = smoothstep(0.42, 0.5, abs(q.xy - 0.5));   // fade out at the border of the map
    return mix(1.0, mix(lit / 9.0, 1.0, max(edge.x, edge.y)), shadowOn);
}

void main() {
    vec4 base = texture(texture0, fragTexCoord * uvTile) * colDiffuse * fragColor;
    if (base.a < 0.04) discard;
    vec3 albedo = toLinear(base.rgb);

    vec3 V = normalize(viewPos - fragPosition);
    vec3 N = normalize(fragNormal);
    if (dot(N, V) < 0.0) N = -N;      // two-sided surfaces

    // Ambient: a bit of light bouncing off the ceiling and floor.
    vec3 light = mix(ambGround, ambSky, N.y * 0.5 + 0.5);
    // Sunlight (outdoor areas).
    light += sunColor * max(dot(N, sunDir), 0.0) * sunlight(fragPosition, N);
    vec3 spec  = vec3(0.0);

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= lightCount) break;
        vec3  L    = lightPos[i] - fragPosition;
        float d    = length(L);
        L /= d;
        float att  = 1.0 / (1.0 + 0.10 * d + 0.12 * d * d);
        if (lightRange[i] > 0.0) { float k = max(1.0 - d / lightRange[i], 0.0); att = k * k; }
        float cone = 0.25 + 0.75 * clamp(L.y, 0.0, 1.0);   // panels shine downwards
        float diff = max(dot(N, L), 0.0);
        light += lightColor[i] * diff * att * cone;
        vec3 H = normalize(L + V);
        spec  += lightColor[i] * pow(max(dot(N, H), 0.0), 18.0) * att * cone;
    }

    // Fake ambient occlusion: darker where walls meet the floor or ceiling,
    // and a little darker close to the floor (under the seats).
    vec3 p = fragPosition;
    float dFloor = p.y - roomMin.y;
    float dCeil  = roomMax.y - p.y;
    float dWall  = min(min(p.x - roomMin.x, roomMax.x - p.x), min(p.z - roomMin.z, roomMax.z - p.z));
    float ao = 1.0;
    ao *= 1.0 - 0.45 * (1.0 - smoothstep(0.0, 0.6, dWall)) * (1.0 - smoothstep(0.0, 0.6, dFloor));
    ao *= 1.0 - 0.35 * (1.0 - smoothstep(0.0, 0.5, dWall)) * (1.0 - smoothstep(0.0, 0.5, dCeil));
    ao *= mix(0.62, 1.0, smoothstep(0.0, 0.55, dFloor));
    ao = mix(1.0, ao, aoAmount);

    vec3 col = albedo * light * ao + spec * 0.05 * ao;
    col = mix(col, albedo * glow, clamp(emissive, 0.0, 1.0));

    // Light haze in the air.
    float dist = length(viewPos - p);
    col = mix(col, fogColor, (1.0 - exp(-dist * dist * fogDensity)) * fogScale);

    // Slight warm grade, tone map, back to sRGB.
    col *= vec3(1.04, 1.0, 0.93);
    col *= mood;
    col = aces(col * 1.1);
    float luma = dot(col, vec3(0.299, 0.587, 0.114));
    col = mix(col, vec3(luma) * vec3(0.86, 0.94, 1.08), freeze);
    finalColor = vec4(pow(col, vec3(1.0 / 2.2)), base.a);
}
)";

} // namespace

LightingSystem::LightingSystem()
{
    shader_ = LoadShaderFromMemory(kVertexShader, kFragmentShader);
    shader_.locs[SHADER_LOC_MATRIX_MODEL]  = GetShaderLocation(shader_, "matModel");
    shader_.locs[SHADER_LOC_MATRIX_NORMAL] = GetShaderLocation(shader_, "matNormal");

    locViewPos_    = GetShaderLocation(shader_, "viewPos");
    locLightCount_ = GetShaderLocation(shader_, "lightCount");
    locLightPos_   = GetShaderLocation(shader_, "lightPos");
    locLightColor_ = GetShaderLocation(shader_, "lightColor");
    locEmissive_   = GetShaderLocation(shader_, "emissive");
    locGlow_       = GetShaderLocation(shader_, "glow");
    locUvTile_     = GetShaderLocation(shader_, "uvTile");
    locRoomMin_    = GetShaderLocation(shader_, "roomMin");
    locRoomMax_    = GetShaderLocation(shader_, "roomMax");
    locFreeze_     = GetShaderLocation(shader_, "freeze");
    locMood_       = GetShaderLocation(shader_, "mood");
    locSunDir_     = GetShaderLocation(shader_, "sunDir");
    locSunColor_   = GetShaderLocation(shader_, "sunColor");
    locAmbSky_     = GetShaderLocation(shader_, "ambSky");
    locAmbGround_  = GetShaderLocation(shader_, "ambGround");
    locFogColor_   = GetShaderLocation(shader_, "fogColor");
    locFogDensity_ = GetShaderLocation(shader_, "fogDensity");
    locAo_         = GetShaderLocation(shader_, "aoAmount");
    locFogScale_   = GetShaderLocation(shader_, "fogScale");
    locLightRange_ = GetShaderLocation(shader_, "lightRange");
    locShadowMap_  = GetShaderLocation(shader_, "shadowMap");
    locLightVP_    = GetShaderLocation(shader_, "lightVP");
    locShadowOn_   = GetShaderLocation(shader_, "shadowOn");
    locShadowTexel_ = GetShaderLocation(shader_, "shadowTexel");
    const int slot = kShadowSlot;
    SetShaderValue(shader_, locShadowMap_, &slot, SHADER_UNIFORM_INT);
    DisableShadow();
    SetEnvironment(Environment::Classroom());
    SetMood(1.0f);

    SetSurface(0.0f, 1.0f, {1.0f, 1.0f});
}

LightingSystem::~LightingSystem()
{
    UnloadShader(shader_);
}

void LightingSystem::SetLights(const std::vector<PointLight>& lights)
{
    const int count = std::min(static_cast<int>(lights.size()), MaxLights);
    Vector3 pos[MaxLights]{};
    Vector3 col[MaxLights]{};
    float range[MaxLights]{};
    for (int i = 0; i < count; ++i) {
        pos[i] = lights[i].position;
        col[i] = lights[i].color;
        range[i] = lights[i].range;
    }
    SetShaderValue(shader_, locLightCount_, &count, SHADER_UNIFORM_INT);
    SetShaderValueV(shader_, locLightPos_, pos, SHADER_UNIFORM_VEC3, MaxLights);
    SetShaderValueV(shader_, locLightColor_, col, SHADER_UNIFORM_VEC3, MaxLights);
    SetShaderValueV(shader_, locLightRange_, range, SHADER_UNIFORM_FLOAT, MaxLights);
}

void LightingSystem::SetFreeze(float amount)
{
    SetShaderValue(shader_, locFreeze_, &amount, SHADER_UNIFORM_FLOAT);
}

void LightingSystem::SetEnvironment(const Environment& e)
{
    const Vector3 sun = Vector3Normalize(e.sunDir);
    SetShaderValue(shader_, locSunDir_, &sun, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locSunColor_, &e.sunColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locAmbSky_, &e.ambientSky, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locAmbGround_, &e.ambientGround, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locFogColor_, &e.fogColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locFogDensity_, &e.fogDensity, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, locAo_, &e.ao, SHADER_UNIFORM_FLOAT);
}

void LightingSystem::SetShadow(const Matrix& lightVP, unsigned int depthId, int mapSize, float strength)
{
    const float texel = 1.0f / static_cast<float>(mapSize);
    SetShaderValueMatrix(shader_, locLightVP_, lightVP);
    SetShaderValue(shader_, locShadowOn_, &strength, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, locShadowTexel_, &texel, SHADER_UNIFORM_FLOAT);
    rlActiveTextureSlot(kShadowSlot);
    rlEnableTexture(depthId);
    rlActiveTextureSlot(0);
}

void LightingSystem::DisableShadow()
{
    const float off = 0.0f;
    SetShaderValue(shader_, locShadowOn_, &off, SHADER_UNIFORM_FLOAT);
}

void LightingSystem::SetMood(float brightness)
{
    SetShaderValue(shader_, locMood_, &brightness, SHADER_UNIFORM_FLOAT);
}

void LightingSystem::SetViewPosition(Vector3 eye)
{
    SetShaderValue(shader_, locViewPos_, &eye, SHADER_UNIFORM_VEC3);
}

void LightingSystem::SetRoomBounds(Vector3 min, Vector3 max)
{
    SetShaderValue(shader_, locRoomMin_, &min, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locRoomMax_, &max, SHADER_UNIFORM_VEC3);
}

void LightingSystem::SetSurface(float emissive, float glow, Vector2 uvTile, float fogScale)
{
    if (fogScale != lastFog_) {
        SetShaderValue(shader_, locFogScale_, &fogScale, SHADER_UNIFORM_FLOAT);
        lastFog_ = fogScale;
    }
    if (emissive != lastEmissive_) {
        SetShaderValue(shader_, locEmissive_, &emissive, SHADER_UNIFORM_FLOAT);
        lastEmissive_ = emissive;
    }
    if (glow != lastGlow_) {
        SetShaderValue(shader_, locGlow_, &glow, SHADER_UNIFORM_FLOAT);
        lastGlow_ = glow;
    }
    if (uvTile.x != lastTile_.x || uvTile.y != lastTile_.y) {
        SetShaderValue(shader_, locUvTile_, &uvTile, SHADER_UNIFORM_VEC2);
        lastTile_ = uvTile;
    }
}
