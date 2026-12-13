#pragma once
// The OOP professor: walks between the whiteboard, the middle of the room
// and the lectern, writing, explaining and checking his laptop.
#include "actors/NPC.h"

#include <vector>

class Professor : public NPC {
public:
    explicit Professor(const TextureBank& textures);

    void CollectColliders(std::vector<BoundingBox>& out) const override;

protected:
    void Think(float dt) override;

private:
    enum Activity { WriteOnBoard, Explain, CheckLaptop };

    struct Stop {
        Vector3 position;
        float faceYawDeg;
        Activity activity;
        float seconds;
    };

    void Walk(float dt, Pose& p);

    std::vector<Stop> route_;
    size_t stop_ = 0;
    bool walking_ = false;
    float walkPhase_ = 0.0f;
};
