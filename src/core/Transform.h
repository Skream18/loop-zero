#pragma once
// Small helpers that build transformation matrices.
// raymath convention: MatrixMultiply(A, B) means "apply A first, then B".
#include "raylib.h"
#include "raymath.h"

namespace xf {

// Scale -> rotate (X pitch, Z roll, Y yaw, in degrees) -> move to position.
inline Matrix Compose(Vector3 position, Vector3 size, Vector3 rotationDeg = {0.0f, 0.0f, 0.0f})
{
    Matrix m = MatrixScale(size.x, size.y, size.z);
    m = MatrixMultiply(m, MatrixRotateX(rotationDeg.x * DEG2RAD));
    m = MatrixMultiply(m, MatrixRotateZ(rotationDeg.z * DEG2RAD));
    m = MatrixMultiply(m, MatrixRotateY(rotationDeg.y * DEG2RAD));
    m = MatrixMultiply(m, MatrixTranslate(position.x, position.y, position.z));
    return m;
}

// The "pose" of an object in the world: turn around Y, then move.
inline Matrix Pose(Vector3 position, float yawDeg)
{
    return MatrixMultiply(MatrixRotateY(yawDeg * DEG2RAD),
                          MatrixTranslate(position.x, position.y, position.z));
}

} // namespace xf
