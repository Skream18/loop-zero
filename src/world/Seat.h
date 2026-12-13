#pragma once
// One upholstered lecture seat with a rounded back, a cushion and a wooden
// writing pad on the right arm. Faces -Z in its local space.
#include "world/SceneObject.h"

enum class Fabric { Green, Yellow, Blue };

class Seat : public PlacedObject {
public:
    // wear: 0 = brand new, 1 = very faded (each seat looks slightly different)
    Seat(Vector3 position, float yawDeg, Fabric fabric, float wear, const TextureBank& textures);

    void Draw(Renderer& r) const override;
    void DrawTransparent(Renderer& r) const override;

    Fabric GetFabric() const { return fabric_; }

private:
    static Color FabricColor(Fabric fabric, float wear);

    Fabric fabric_;
    Color color_;
};
