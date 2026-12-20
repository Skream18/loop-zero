#pragma once
// Abstract base for every character in the classroom.
// An NPC HAS a body and a dialogue tree (composition) and IS a scene object
// (inheritance). Subclasses decide WHAT to do in Think() and what they say
// in BuildDialogue()/DialogueStart(); blending, walking, drawing, shadows and
// looking at people are shared here.
#include "actors/HumanoidBody.h"
#include "dialogue/Dialogue.h"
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
    void SetFocus(Vector3 point) { focus_ = point; }            // where the lecture is (the professor)
    void SetSpeaking(bool speaking) { speaking_ = speaking; }   // mouth moves
    void SetLoopMinute(float minute) { minute_ = minute; }      // minutes since 11:00
    void SetTalkingToPlayer(bool talking) { talkingToPlayer_ = talking; }

    // Possession: while you control this character, the player drives it.
    void SetPossessed(bool possessed);
    bool Possessed() const { return possessed_; }
    void DriveTo(Vector3 feet, float yawDeg);
    Vector3 Home() const { return home_; }

    // Reactions.
    void Startle(float seconds) { startle_ = seconds; }     // hit, shoved, wrestled
    void Chatter(float seconds) { chatter_ = seconds; }     // talk to the neighbours
    bool Chattering() const { return chatter_ > 0.0f; }
    bool IsSpeaking() const { return speaking_; }
    bool IsWalking() const { return stepped_; }   // moved its legs this frame (footsteps)

    // Conversation.
    const DialogueTree& Dialogue() const { return dialogue_; }
    virtual int DialogueStart(const DialogueContext& /*ctx*/) const { return 0; }
    int Trust() const { return trust_; }
    void AddTrust(int amount) { trust_ += amount; }
    virtual bool CanTalk() const { return visible_; }
    virtual void OnLoopFlag(const std::string& /*flag*/) {}   // a dialogue choice changed this loop

    // Horror mode: stare at the player when unseen, freeze when seen.
    void SetStare(bool stare) { stare_ = stare; }
    void SetHidden(bool hidden) { visible_ = !hidden; }

    const std::string& Name() const { return name_; }
    const std::string& Role() const { return role_; }
    const Appearance& Look() const { return body_.Look(); }
    Vector3 HeadPosition() const;
    Vector3 GetPosition() const { return position_; }
    bool IsVisible() const { return visible_; }

protected:
    virtual void Think(float dt) = 0;               // set target_ for this frame
    virtual void DrawProps(Renderer& /*r*/) const {}

    // Helpers for subclasses.
    bool PlayerNear(float distance) const;
    void LookAt(Pose& p, Vector3 worldPoint, float headLimitDeg, float torsoShare) const;
    bool WalkTowards(Vector3 goal, float speed, float dt, Pose& p);   // true once arrived
    void AnimateWalk(Pose& p, float dt, float speedFactor);
    void TurnTowards(float yawDeg, float dt, float rate = 4.0f);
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
    float minute_ = 0.0f;
    int activity_ = 0;
    float activityTime_ = 0.0f;
    float activityLength_ = 0.0f;
    bool speaking_ = false;
    bool talkingToPlayer_ = false;
    bool visible_ = true;
    bool possessed_ = false;
    bool returning_ = false;
    Vector3 home_{};
    float homeYaw_ = 0.0f;
    Vector3 lastDriven_{};
    float startle_ = 0.0f;
    float chatter_ = 0.0f;
    bool stare_ = false;
    bool stepped_ = false;
    int trust_ = 0;
    HeldItem leftItem_ = HeldItem::None;
    HeldItem rightItem_ = HeldItem::None;
    Vector3 playerEye_{0, -100, 0};
    Vector3 focus_{0, 1.6f, -4.0f};
    HumanoidBody body_;
    DialogueTree dialogue_;
    const TextureBank& textures_;

private:
    float walkPhase_ = 0.0f;
    std::string name_;
    std::string role_;
    std::mt19937 rng_;
};
