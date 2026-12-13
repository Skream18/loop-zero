#pragma once
// The whole classroom: builds and owns every scene object.
// Game code only talks to Classroom, never to individual chairs or lamps.
#include "loop/LoopListener.h"
#include "world/SceneObject.h"

#include <memory>
#include <vector>

class Classroom : public LoopListener {
public:
    explicit Classroom(const TextureBank& textures);

    void Update(float dt);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;

    std::vector<PointLight> Lights() const;
    std::vector<BoundingBox> Colliders() const;
    BoundingBox Bounds() const;
    void SetClockTime(float minutesSinceMidnight);
    void SetDoorOpen(float amount);

    // A new loop: everything you broke or moved is back the way it was.
    void OnLoopReset(int newLoop) override;

    // Switchboard.
    void SetPower(Power line, bool on);
    void ProjectorMessage(const char* text);
    void SetGhostDesks(bool on);   // the glitch duplicates desks
    bool Powered(Power line) const { return power_[static_cast<int>(line)]; }
    bool FansStopped() const;

    // The chaos-meter glitch: lights stutter for a few seconds.
    void Glitch(float seconds);
    bool Glitching() const { return glitch_ > 0.0f; }

    // Benches: find the one nearest a point, shove it, ask if a given one moved.
    class SeatRow* NearestRow(Vector3 point, float maxDistance) const;
    bool RowMoved(int row, int block) const;

    class WallClock& Clock() { return *clock_; }
    const class WallClock& Clock() const { return *clock_; }

private:
    void BuildSeating(const TextureBank& textures);
    void BuildFixtures(const TextureBank& textures);

    std::vector<std::unique_ptr<SceneObject>> objects_;
    std::vector<class SeatRow*> rows_;           // [row * 3 + block]
    std::vector<class CeilingFan*> fans_;
    bool power_[4] = {true, true, true, true};
    float glitch_ = 0.0f;
    class WallClock* clock_ = nullptr;
    class Room* room_ = nullptr;
    class ProjectorScreen* projector_ = nullptr;
    std::vector<class GhostRow*> ghosts_;
};
