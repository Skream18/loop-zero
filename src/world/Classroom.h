#pragma once
// The whole classroom: builds and owns every scene object.
// Game code only talks to Classroom, never to individual chairs or lamps.
#include "world/SceneObject.h"

#include <memory>
#include <vector>

class Classroom {
public:
    explicit Classroom(const TextureBank& textures);

    void Update(float dt);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;

    std::vector<PointLight> Lights() const;
    const std::vector<BoundingBox>& Colliders() const { return colliders_; }
    BoundingBox Bounds() const;
    void SetClockTime(float minutesSinceMidnight);
    void SetDoorOpen(float amount);

private:
    void BuildSeating(const TextureBank& textures);
    void BuildFixtures(const TextureBank& textures);

    std::vector<std::unique_ptr<SceneObject>> objects_;
    std::vector<BoundingBox> colliders_;
    class WallClock* clock_ = nullptr;
    class Room* room_ = nullptr;
};
