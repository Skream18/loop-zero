#pragma once
// Abstract base for every character in the classroom.
// An NPC HAS a body (composition) and IS a scene object (inheritance).
// Subclasses only decide WHAT to do in Think(); blending, drawing, shadows
// and looking at people are shared here.
#include "actors/HumanoidBody.h"
#include "world/SceneObject.h"

#include <random>
#include <string>

class NPC : public SceneObject {
public:
    NPC(std::string name, std::string role, const Appearance& look, Vector3 position, float yawDeg,
        const TextureBank& textures, unsigned int seed);

    void Update(float dt) override;                 // Think() + smooth blend
    void Draw(Renderer& r) const override;
    void DrawTransparent(Renderer& r) const override;

    void SetPlayerEye(Vector3 eye) { playerEye_ = eye; }
    void SetFocus(Vector3 point) { focus_ = point; }   // where the lecture is (the professor)
    void SetSpeaking(bool speaking) { speaking_ = speaking; }   // driven by the lecture script

    const std::string& Name() const { return name_; }
    const std::string& Role() const { return role_; }
    Vector3 HeadPosition() const;
    Vector3 GetPosition() const { return position_; }

protected:
    virtual void Think(float dt) = 0;               // set target_ for this frame
    virtual void DrawProps(Renderer& /*r*/) const {}

    // Helpers for subclasses.
    bool PlayerNear(float distance) const;
    void LookAt(Pose& p, Vector3 worldPoint, float headLimitDeg, float torsoShare) const;
    float Random(float lo, float hi);
    static float Talk(float t);                      // natural-looking mouth movement
    Matrix Root() const { return xf::Pose(position_, yawDeg_); }

    // A tiny activity timer: subclasses switch behaviour when it runs out.
    bool ActivityFinished() const { return activityTime_ >= activityLength_; }
    void StartActivity(int activity, float lengthSeconds);

    Vector3 position_;
    float yawDeg_;
    Pose pose_;
    Pose target_;
    float blendSpeed_ = 6.0f;
    float time_ = 0.0f;
    int activity_ = 0;
    float activityTime_ = 0.0f;
    float activityLength_ = 0.0f;
    bool speaking_ = false;
    HeldItem leftItem_ = HeldItem::None;
    HeldItem rightItem_ = HeldItem::None;
    Vector3 playerEye_{0, -100, 0};
    Vector3 focus_{0, 1.6f, -4.0f};
    HumanoidBody body_;
    const TextureBank& textures_;

private:
    std::string name_;
    std::string role_;
    std::mt19937 rng_;
};
