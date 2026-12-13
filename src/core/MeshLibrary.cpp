#include "core/MeshLibrary.h"

#include "raymath.h"

#include <cmath>
#include <vector>

namespace {

// One vertex while we build a mesh on the CPU.
struct Vertex {
    Vector3 position;
    Vector3 normal;
    Vector2 uv;
};

// Copies a plain triangle list into a raylib Mesh and sends it to the GPU.
Mesh UploadTriangles(const std::vector<Vertex>& verts)
{
    Mesh mesh{};
    mesh.vertexCount   = static_cast<int>(verts.size());
    mesh.triangleCount = mesh.vertexCount / 3;
    mesh.vertices  = static_cast<float*>(MemAlloc(static_cast<unsigned int>(sizeof(float) * 3 * verts.size())));
    mesh.normals   = static_cast<float*>(MemAlloc(static_cast<unsigned int>(sizeof(float) * 3 * verts.size())));
    mesh.texcoords = static_cast<float*>(MemAlloc(static_cast<unsigned int>(sizeof(float) * 2 * verts.size())));

    for (size_t i = 0; i < verts.size(); ++i) {
        mesh.vertices[i * 3 + 0]  = verts[i].position.x;
        mesh.vertices[i * 3 + 1]  = verts[i].position.y;
        mesh.vertices[i * 3 + 2]  = verts[i].position.z;
        mesh.normals[i * 3 + 0]   = verts[i].normal.x;
        mesh.normals[i * 3 + 1]   = verts[i].normal.y;
        mesh.normals[i * 3 + 2]   = verts[i].normal.z;
        mesh.texcoords[i * 2 + 0] = verts[i].uv.x;
        mesh.texcoords[i * 2 + 1] = verts[i].uv.y;
    }
    UploadMesh(&mesh, false);
    return mesh;
}

} // namespace

MeshLibrary::MeshLibrary()
{
    meshes_[static_cast<int>(Shape::Cube)]     = GenMeshCube(1.0f, 1.0f, 1.0f);
    meshes_[static_cast<int>(Shape::Slab)]     = MakeRoundedSlab();
    meshes_[static_cast<int>(Shape::Cylinder)] = GenMeshCylinder(1.0f, 1.0f, 28);
    meshes_[static_cast<int>(Shape::Sphere)]   = GenMeshSphere(1.0f, 24, 32);
    meshes_[static_cast<int>(Shape::Quad)]     = MakeQuad();
}

MeshLibrary::~MeshLibrary()
{
    for (Mesh& m : meshes_) UnloadMesh(m);
}

// A padded panel with a rounded top and softly bevelled edges: the shape of
// the seat backs, cushions and writing pads in the classroom.
Mesh MeshLibrary::MakeRoundedSlab()
{
    // 1) The 2D outline (a rectangle with small bottom and big top corners).
    struct ProfilePoint { Vector2 p; Vector2 n; };
    std::vector<ProfilePoint> outline;

    auto addArc = [&outline](Vector2 centre, float radius, float fromDeg, float toDeg, int steps) {
        for (int i = 0; i < steps; ++i) {
            const float a = (fromDeg + (toDeg - fromDeg) * static_cast<float>(i) / steps) * DEG2RAD;
            const Vector2 n{std::cos(a), std::sin(a)};
            outline.push_back({{centre.x + n.x * radius, centre.y + n.y * radius}, n});
        }
    };
    const float rb = 0.08f;  // bottom corner radius
    const float rt = 0.42f;  // top corner radius (makes the round "tombstone" back)
    addArc({ 0.5f - rb, rb},        rb, -90.0f,   0.0f, 6);
    addArc({ 0.5f - rt, 1.0f - rt}, rt,   0.0f,  90.0f, 14);
    addArc({-0.5f + rt, 1.0f - rt}, rt,  90.0f, 180.0f, 14);
    addArc({-0.5f + rb, rb},        rb, 180.0f, 270.0f, 6);
    const int n = static_cast<int>(outline.size());

    // 2) Extrude the outline through four "rings" so the edges look padded.
    struct Ring { float z; float scale; float normalZ; };
    const Ring rings[4] = {{-0.5f, 0.90f, -0.8f}, {-0.34f, 1.0f, 0.0f},
                           { 0.34f, 1.0f,  0.0f}, { 0.5f, 0.90f,  0.8f}};

    auto ringVertex = [&](int ring, int i) {
        const ProfilePoint& pp = outline[i % n];
        const Ring& r = rings[ring];
        const Vector3 pos{pp.p.x * r.scale, 0.5f + (pp.p.y - 0.5f) * r.scale, r.z};
        const Vector3 nor = Vector3Normalize({pp.n.x, pp.n.y, r.normalZ});
        return Vertex{pos, nor, {static_cast<float>(i) / n, ring / 3.0f}};
    };

    std::vector<Vertex> v;
    for (int ring = 0; ring < 3; ++ring) {
        for (int i = 0; i < n; ++i) {
            const Vertex a = ringVertex(ring, i),     b = ringVertex(ring, i + 1);
            const Vertex c = ringVertex(ring + 1, i), d = ringVertex(ring + 1, i + 1);
            v.insert(v.end(), {a, c, b, b, c, d});
        }
    }

    // 3) Flat front and back caps (the outline is convex, so a fan works).
    for (int cap = 0; cap < 2; ++cap) {
        const Ring& r = rings[cap == 0 ? 0 : 3];
        const Vector3 normal{0.0f, 0.0f, cap == 0 ? -1.0f : 1.0f};
        const Vertex centre{{0.0f, 0.5f, r.z}, normal, {0.5f, 0.5f}};
        for (int i = 0; i < n; ++i) {
            Vertex a = ringVertex(cap == 0 ? 0 : 3, i);
            Vertex b = ringVertex(cap == 0 ? 0 : 3, i + 1);
            a.normal = b.normal = normal;
            a.uv = {a.position.x + 0.5f, 1.0f - a.position.y};
            b.uv = {b.position.x + 0.5f, 1.0f - b.position.y};
            v.insert(v.end(), {centre, a, b});
        }
    }
    return UploadTriangles(v);
}

// A 1x1 square facing +Z. Texture top-left is at the quad's top-left.
Mesh MeshLibrary::MakeQuad()
{
    const Vector3 nrm{0.0f, 0.0f, 1.0f};
    const Vertex tl{{-0.5f,  0.5f, 0.0f}, nrm, {0.0f, 0.0f}};
    const Vertex tr{{ 0.5f,  0.5f, 0.0f}, nrm, {1.0f, 0.0f}};
    const Vertex bl{{-0.5f, -0.5f, 0.0f}, nrm, {0.0f, 1.0f}};
    const Vertex br{{ 0.5f, -0.5f, 0.0f}, nrm, {1.0f, 1.0f}};
    return UploadTriangles({bl, br, tr, bl, tr, tl});
}
