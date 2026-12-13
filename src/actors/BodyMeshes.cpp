#include "actors/BodyMeshes.h"

#include "raymath.h"

#include <cmath>

namespace {

// Fills a raylib mesh from vertex / normal / uv / index arrays and uploads it.
Mesh Upload(const std::vector<Vector3>& pos, const std::vector<Vector3>& nrm, const std::vector<Vector2>& uv,
            const std::vector<unsigned short>& idx)
{
    Mesh m{};
    m.vertexCount = static_cast<int>(pos.size());
    m.triangleCount = static_cast<int>(idx.size() / 3);
    m.vertices = static_cast<float*>(MemAlloc(static_cast<unsigned int>(pos.size() * 3 * sizeof(float))));
    m.normals = static_cast<float*>(MemAlloc(static_cast<unsigned int>(pos.size() * 3 * sizeof(float))));
    m.texcoords = static_cast<float*>(MemAlloc(static_cast<unsigned int>(pos.size() * 2 * sizeof(float))));
    m.indices = static_cast<unsigned short*>(MemAlloc(static_cast<unsigned int>(idx.size() * sizeof(unsigned short))));
    for (size_t i = 0; i < pos.size(); ++i) {
        m.vertices[i * 3 + 0] = pos[i].x;
        m.vertices[i * 3 + 1] = pos[i].y;
        m.vertices[i * 3 + 2] = pos[i].z;
        m.normals[i * 3 + 0] = nrm[i].x;
        m.normals[i * 3 + 1] = nrm[i].y;
        m.normals[i * 3 + 2] = nrm[i].z;
        m.texcoords[i * 2 + 0] = uv[i].x;
        m.texcoords[i * 2 + 1] = uv[i].y;
    }
    for (size_t i = 0; i < idx.size(); ++i) m.indices[i] = idx[i];
    UploadMesh(&m, false);
    return m;
}

} // namespace

Mesh MakeLoft(const std::vector<LoftRing>& rings, int seg)
{
    std::vector<Vector3> pos, nrm;
    std::vector<Vector2> uv;
    std::vector<unsigned short> idx;
    const int n = static_cast<int>(rings.size());

    // Grid of vertices: one ring of (seg + 1) points per cross-section.
    for (int r = 0; r < n; ++r) {
        for (int s = 0; s <= seg; ++s) {
            const float a = 2.0f * PI * static_cast<float>(s) / static_cast<float>(seg);
            const LoftRing& R = rings[static_cast<size_t>(r)];
            pos.push_back({std::cos(a) * R.rx, R.y, R.z + std::sin(a) * R.rz});
            nrm.push_back({0, 0, 0});
            uv.push_back({static_cast<float>(s) / seg, 1.0f - static_cast<float>(r) / (n - 1)});
        }
    }
    auto at = [seg](int r, int s) { return static_cast<unsigned short>(r * (seg + 1) + s); };
    for (int r = 0; r < n - 1; ++r) {
        for (int s = 0; s < seg; ++s) {
            idx.insert(idx.end(), {at(r, s), at(r + 1, s), at(r, s + 1), at(r, s + 1), at(r + 1, s), at(r + 1, s + 1)});
        }
    }
    // Caps: a centre point at each end so the surface is closed.
    for (int end = 0; end < 2; ++end) {
        const LoftRing& R = rings[end == 0 ? 0 : static_cast<size_t>(n - 1)];
        const unsigned short c = static_cast<unsigned short>(pos.size());
        pos.push_back({0, R.y, R.z});
        nrm.push_back({0, 0, 0});
        uv.push_back({0.5f, end == 0 ? 1.0f : 0.0f});
        const int r = end == 0 ? 0 : n - 1;
        for (int s = 0; s < seg; ++s) {
            if (end == 0) idx.insert(idx.end(), {c, at(r, s), at(r, s + 1)});
            else idx.insert(idx.end(), {c, at(r, s + 1), at(r, s)});
        }
    }
    // Smooth normals: add up the face normals touching each vertex.
    for (size_t i = 0; i + 2 < idx.size(); i += 3) {
        const Vector3 a = pos[idx[i]], b = pos[idx[i + 1]], c = pos[idx[i + 2]];
        const Vector3 fn = Vector3CrossProduct(Vector3Subtract(b, a), Vector3Subtract(c, a));
        for (int k = 0; k < 3; ++k) nrm[idx[i + k]] = Vector3Add(nrm[idx[i + k]], fn);
    }
    // The seam (s = 0 and s = seg) shares a position: share the normal too.
    for (int r = 0; r < n; ++r) {
        const Vector3 sum = Vector3Add(nrm[at(r, 0)], nrm[at(r, seg)]);
        nrm[at(r, 0)] = nrm[at(r, seg)] = sum;
    }
    for (Vector3& v : nrm) v = Vector3Normalize(v);
    return Upload(pos, nrm, uv, idx);
}

Mesh MakeTaperedCapsule(float length, float rTop, float rBottom, float bulgeAt, float bulge)
{
    std::vector<LoftRing> rings;
    const int capSteps = 5;
    // Bottom cap (rounded), shaft, top cap: listed bottom to top.
    for (int i = capSteps; i >= 1; --i) {
        const float a = static_cast<float>(i) / capSteps * (PI / 2);
        rings.push_back({-length - std::sin(a) * rBottom * 0.9f, std::cos(a) * rBottom, std::cos(a) * rBottom});
    }
    const int shaft = 8;
    for (int i = 0; i <= shaft; ++i) {
        const float t = static_cast<float>(i) / shaft;   // 0 bottom .. 1 top
        float r = rBottom + (rTop - rBottom) * t;
        if (bulgeAt >= 0.0f) r += bulge * std::exp(-std::pow((t - bulgeAt) * 4.0f, 2.0f));   // muscle / calf
        rings.push_back({-length + length * t, r, r * 0.95f});
    }
    for (int i = 1; i <= capSteps; ++i) {
        const float a = static_cast<float>(i) / capSteps * (PI / 2);
        rings.push_back({std::sin(a) * rTop * 0.9f, std::cos(a) * rTop, std::cos(a) * rTop * 0.95f});
    }
    return MakeLoft(rings, 18);
}

// ------------------------------------------------------------------ the body
BodyMeshes::BodyMeshes(const Appearance& look)
{
    const float sw = look.shoulderWidth;

    // Torso in the spine's space: waist -> belly -> chest -> sloping shoulders -> neck.
    torso = MakeLoft({
        {-0.07f, 0.140f * sw, 0.098f, 0.0f},
        {0.04f, 0.136f * sw, 0.096f, 0.0f},
        {0.14f, 0.144f * sw, 0.100f, -0.004f},
        {0.25f, 0.160f * sw, 0.106f, -0.008f},
        {0.34f, 0.172f * sw, 0.108f, -0.006f},
        {0.40f, 0.178f * sw, 0.094f, 0.0f},
        {0.445f, 0.140f * sw, 0.078f, 0.004f},
        {0.48f, 0.075f, 0.060f, 0.006f},
        {0.50f, 0.050f, 0.048f, 0.008f},
    });
    // Hips / pelvis (trousers) in the pelvis's space, overlapping the waist.
    hips = MakeLoft({
        {-0.13f, 0.090f, 0.080f, 0.0f},
        {-0.08f, 0.150f, 0.104f, 0.004f},
        {0.00f, 0.158f, 0.108f, 0.008f},
        {0.08f, 0.148f, 0.102f, 0.004f},
        {0.14f, 0.140f, 0.098f, 0.0f},
    });
    neck = MakeTaperedCapsule(0.12f, 0.046f, 0.054f);

    // Head in the head's space (origin = top of the neck, face towards -z):
    // narrow chin, jawline, cheekbones, wide cranium, rounded top.
    head = MakeLoft({
        {0.000f, 0.040f, 0.040f, 0.010f},
        {0.025f, 0.058f, 0.068f, -0.012f},
        {0.050f, 0.068f, 0.086f, -0.022f},   // chin / jaw
        {0.080f, 0.082f, 0.098f, -0.014f},
        {0.115f, 0.090f, 0.106f, -0.004f},   // cheekbones
        {0.155f, 0.096f, 0.110f, 0.004f},    // temples / brow
        {0.195f, 0.094f, 0.106f, 0.010f},
        {0.228f, 0.078f, 0.090f, 0.012f},
        {0.252f, 0.048f, 0.056f, 0.012f},
        {0.262f, 0.010f, 0.012f, 0.012f},
    }, 28);
    // Hair cap: lower rings sit further back so the face stays clear.
    const bool full = look.hair == HairStyle::CurlyFull;
    const float puff = full ? 1.12f : (look.hair == HairStyle::ShortGrey ? 1.02f : 1.06f);
    hairCap = MakeLoft({
        {0.070f, 0.090f, 0.080f, 0.050f},
        {0.120f, 0.101f * puff, 0.104f * puff, 0.024f},
        {0.168f, 0.104f * puff, 0.116f * puff, 0.008f},
        {0.215f, 0.099f * puff, 0.110f * puff, 0.010f},
        {0.255f, 0.070f * puff, 0.080f * puff, 0.012f},
        {0.272f + (puff - 1.0f) * 0.15f, 0.015f, 0.018f, 0.012f},
    }, 28);
    // Beard: wraps the jaw and chin from ear to ear.
    beard = MakeLoft({
        {0.018f, 0.050f, 0.064f, -0.018f},
        {0.045f, 0.072f, 0.092f, -0.026f},
        {0.072f, 0.083f, 0.100f, -0.013f},
        {0.090f, 0.078f, 0.094f, 0.006f},
        {0.098f, 0.050f, 0.050f, 0.03f},
    }, 24);
    nose = MakeTaperedCapsule(0.035f, 0.009f, 0.016f);
    ear = MakeLoft({{-0.025f, 0.006f, 0.012f}, {-0.01f, 0.010f, 0.020f}, {0.015f, 0.010f, 0.020f}, {0.028f, 0.005f, 0.012f}}, 12);

    // Arms: shoulder -> elbow -> wrist, with a slight bicep / forearm bulge.
    upperArm = MakeTaperedCapsule(0.28f, 0.050f, 0.040f, 0.7f, 0.006f);
    forearm = MakeTaperedCapsule(0.255f, 0.040f, 0.030f, 0.75f, 0.006f);
    palm = MakeLoft({{-0.085f, 0.030f, 0.012f}, {-0.075f, 0.040f, 0.016f}, {-0.040f, 0.042f, 0.019f},
                     {-0.010f, 0.034f, 0.018f}, {0.0f, 0.028f, 0.017f}}, 16);
    finger = MakeTaperedCapsule(0.065f, 0.0095f, 0.0075f);
    thumb = MakeTaperedCapsule(0.05f, 0.011f, 0.009f);

    // Legs: thigh tapers to the knee, shin has a calf.
    thigh = MakeTaperedCapsule(0.44f, 0.080f, 0.058f, 0.8f, 0.008f);
    shin = MakeTaperedCapsule(0.42f, 0.056f, 0.040f, 0.75f, 0.012f);
    // Shoe, built along +y and turned to point forward when drawn: heel -> toe.
    shoe = MakeLoft({{-0.075f, 0.040f, 0.030f}, {-0.06f, 0.048f, 0.040f}, {0.02f, 0.052f, 0.044f},
                     {0.10f, 0.050f, 0.036f}, {0.15f, 0.040f, 0.026f}, {0.175f, 0.020f, 0.014f}}, 18);

    // Clothing pieces.
    sleeve = MakeTaperedCapsule(0.14f, 0.058f, 0.052f);
    collar = MakeLoft({{0.0f, 0.062f, 0.056f}, {0.03f, 0.058f, 0.052f}}, 20);
}

std::vector<Mesh*> BodyMeshes::All()
{
    return {&torso, &hips, &neck, &head, &hairCap, &beard, &nose, &ear, &upperArm, &forearm, &palm, &finger,
            &thumb, &thigh, &shin, &shoe, &sleeve, &collar};
}

BodyMeshes::~BodyMeshes()
{
    for (Mesh* m : All()) UnloadMesh(*m);
}
