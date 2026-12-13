#pragma once
// The OOP professor: walks between the whiteboard, the middle of the room
// and the lectern, writing, explaining and checking his laptop.
#include "actors/NPC.h"

#include <vector>

class Professor : public NPC {
public:
    Professor(const TextureBank& textures, bool faceless = false);

    void CollectColliders(std::vector<BoundingBox>& out) const override;
    bool CanTalk() const override { return !dropped_; }

    // 11:10: the marker slips out of his hand.
    void DropMarker();

    // Abdur interrupts: he stops and turns to look at someone for a while.
    void Distract(Vector3 lookAt, float seconds);
    bool Distracted() const { return distract_ > 0.0f; }

protected:
    void Think(float dt) override;
    void DrawProps(Renderer& r) const override;

private:
    enum Activity { WriteOnBoard, Explain, CheckLaptop };

    struct Stop {
        Vector3 position;
        float faceYawDeg;
        Activity activity;
        float seconds;
    };

    void BuildDialogue();

    bool dropped_ = false;
    float distract_ = 0.0f;
    Vector3 distractAt_{};
    Vector3 markerPos_{};
    Vector3 markerVel_{};
    float markerSpin_ = 0.0f;

    std::vector<Stop> route_;
    size_t stop_ = 0;
    bool walking_ = false;
};
