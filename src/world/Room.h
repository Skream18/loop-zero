#pragma once
// The shell of the classroom: floor, ceiling, walls, trim, windows and door.
#include "world/SceneObject.h"

class Room : public SceneObject {
public:
    explicit Room(const TextureBank& textures);

    void Draw(Renderer& r) const override;
    void CollectLights(std::vector<PointLight>& out) const override;

    void SetDoorOpen(float amount) { doorOpen_ = amount; }   // 0 closed .. 1 open

private:
    void DrawWalls(Renderer& r) const;
    void DrawTrim(Renderer& r) const;
    void DrawWindow(Renderer& r, float centreZ, bool withLedge) const;
    void DrawDoor(Renderer& r) const;

    const TextureBank& textures_;
    float doorOpen_ = 0.0f;
};
