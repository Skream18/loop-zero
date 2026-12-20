#include "roam/SkyDome.h"

#include "core/Transform.h"

namespace {

const char* kVs = R"(
#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
out vec3 dir;
void main() {
    dir = vertexPosition;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

const char* kFs = R"(
#version 330
in vec3 dir;
uniform vec3 skyTop;
uniform vec3 skyHorizon;
uniform vec3 sunDir;
uniform float night;
uniform float time;
out vec4 finalColor;

// Whole-number hash: exactly the same on both sides of a cell border on every GPU.
float hash(vec2 p) {
    uvec2 q = uvec2(ivec2(floor(p))) * uvec2(1597334673u, 3812015801u);
    uint n = (q.x ^ q.y) * 1597334673u;
    return float(n >> 8) / 16777215.0;
}
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i) { s += a * noise(p); p *= 2.03; a *= 0.5; }
    return s;
}

void main() {
    vec3 d = normalize(dir);
    float h = d.y;
    vec3 col = mix(skyHorizon, skyTop, pow(clamp(h, 0.0, 1.0), 0.45));
    col = mix(col, skyHorizon * 0.85, smoothstep(0.0, -0.25, h));   // below the horizon

    // Sun: wide glow plus a bright disc. Moon: a small pale disc opposite it.
    float sd = max(dot(d, sunDir), 0.0);
    col += vec3(1.0, 0.75, 0.5) * pow(sd, 12.0) * 0.22 * (1.0 - night);
    col = mix(col, vec3(1.0, 0.96, 0.86), smoothstep(0.9993, 0.9997, sd) * (1.0 - night));
    float md = max(dot(d, -sunDir), 0.0);
    col = mix(col, vec3(0.92, 0.94, 1.0), smoothstep(0.9990, 0.9994, md) * night);

    // Stars.
    if (h > 0.0) {
        vec2 p = d.xz / (1.0 + h) * 110.0, cell = floor(p);
        if (hash(cell) > 0.965) {
            vec2 at = 0.3 + 0.4 * vec2(hash(cell + 31.0), hash(cell + 67.0));
            float bright = 0.35 + 0.65 * hash(cell + 101.0);
            float star = 1.0 - smoothstep(0.05, 0.17, length(fract(p) - at));
            col += vec3(0.95, 0.97, 1.0) * star * bright * night * night * smoothstep(0.02, 0.3, h);
        }
    }
    // Clouds drifting slowly.
    if (h > 0.02) {
        vec2 uv = d.xz / (h + 0.25) * 1.5 + vec2(time * 0.006, time * 0.002);
        float c = smoothstep(0.48, 0.82, fbm(uv)) * smoothstep(0.02, 0.25, h);
        vec3 lit = mix(vec3(0.97, 0.97, 0.98), skyHorizon, 0.35) * (1.0 - 0.75 * night);
        col = mix(col, lit, c * 0.75);
    }
    finalColor = vec4(col, 1.0);
}
)";

} // namespace

SkyDome::SkyDome(const MeshLibrary& meshes) : meshes_(meshes)
{
    shader_ = LoadShaderFromMemory(kVs, kFs);
    locTop_ = GetShaderLocation(shader_, "skyTop");
    locHorizon_ = GetShaderLocation(shader_, "skyHorizon");
    locSun_ = GetShaderLocation(shader_, "sunDir");
    locNight_ = GetShaderLocation(shader_, "night");
    locTime_ = GetShaderLocation(shader_, "time");
    material_ = LoadMaterialDefault();
    material_.shader = shader_;
}

SkyDome::~SkyDome()
{
    MemFree(material_.maps);
    UnloadShader(shader_);
}

void SkyDome::Draw(Vector3 eye, const SkyParams& p)
{
    SetShaderValue(shader_, locTop_, &p.top, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locHorizon_, &p.horizon, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locSun_, &p.sunDir, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, locNight_, &p.night, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, locTime_, &p.time, SHADER_UNIFORM_FLOAT);
    DrawMesh(meshes_.Get(Shape::Sphere), material_, xf::Compose(eye, {900, 900, 900}));
}
