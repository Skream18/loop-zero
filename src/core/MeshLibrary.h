#pragma once
// Owns the handful of basic shapes every object in the room is built from.
// Objects never create meshes themselves; they ask the library (shared, cheap).
#include "raylib.h"

#include <array>

enum class Shape {
    Cube,      // 1x1x1, centred on the origin
    Slab,      // upholstered rounded panel: x -0.5..0.5, y 0..1 (rounded top), z -0.5..0.5
    Cylinder,  // radius 1, from y = 0 up to y = 1
    Sphere,    // radius 1
    Quad,      // flat 1x1 square in the XY plane, facing +Z
    Count
};

class MeshLibrary {
public:
    MeshLibrary();
    ~MeshLibrary();
    MeshLibrary(const MeshLibrary&) = delete;
    MeshLibrary& operator=(const MeshLibrary&) = delete;

    const Mesh& Get(Shape shape) const { return meshes_[static_cast<int>(shape)]; }

private:
    static Mesh MakeRoundedSlab();
    static Mesh MakeQuad();

    std::array<Mesh, static_cast<int>(Shape::Count)> meshes_{};
};
