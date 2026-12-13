#pragma once
// Base classes for everything that lives in the classroom.
//
//   SceneObject   - abstract: can update, draw, block the player, give off light
//   PlacedObject  - a SceneObject with a position + facing, built from parts
//                   described in its own local space
#include "core/LightingSystem.h"
#include "core/Renderer.h"
#include "core/TextureBank.h"
#include "core/Transform.h"
#include "raylib.h"

#include <vector>

// Circuits on the switchboard by the door.
enum class Power { Lights, Fans, Projector, AC };

class SceneObject {
public:
    virtual ~SceneObject() = default;

    virtual void Update(float /*dt*/) {}
    virtual void Draw(Renderer& renderer) const = 0;          // solid pass
    virtual void DrawTransparent(Renderer& /*renderer*/) const {}  // shadows / glass pass
    virtual void CollectColliders(std::vector<BoundingBox>& /*out*/) const {}
    virtual void CollectLights(std::vector<PointLight>& /*out*/) const {}
    virtual void SetPowered(Power /*line*/, bool /*on*/) {}   // switchboard
    virtual void SetGlitch(bool /*on*/) {}                  // chaos-meter glitch
};

class PlacedObject : public SceneObject {
public:
    PlacedObject(Vector3 position, float yawDeg, const TextureBank& textures)
        : position_(position), yawDeg_(yawDeg), textures_(textures) {}

    Vector3 GetPosition() const { return position_; }
    void MoveBy(Vector3 d) { position_ = Vector3Add(position_, d); }

protected:
    // World matrix for a part given in the object's local space.
    Matrix Part(Vector3 localCentre, Vector3 size, Vector3 rotationDeg = {0, 0, 0}) const
    {
        return MatrixMultiply(xf::Compose(localCentre, size, rotationDeg), xf::Pose(position_, yawDeg_));
    }

    // Local point -> world point.
    Vector3 ToWorld(Vector3 local) const
    {
        return Vector3Transform(local, xf::Pose(position_, yawDeg_));
    }

    // Draws a soft contact shadow on the floor under the object.
    void DrawFloorShadow(Renderer& r, Vector3 localCentre, Vector2 size, unsigned char strength) const
    {
        r.Draw(Shape::Quad, Part({localCentre.x, 0.004f, localCentre.z}, {size.x, size.y, 1.0f}, {-90, 0, 0}),
               {0, 0, 0, strength}, Surface{&textures_.Blob(), {1, 1}, 1.0f, 0.0f});
    }

    Vector3 position_;
    float yawDeg_;
    const TextureBank& textures_;
};
