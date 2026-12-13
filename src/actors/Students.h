#pragma once
// The three classmates. Each one overrides Think() with its own personality.
#include "actors/NPC.h"
#include "gameplay/Ability.h"

// Abdur Rehman: can't stay quiet. Turns round, chats, interrupts, laughs at his own jokes.
class AbdurRehman : public NPC, public Playable {
public:
    AbdurRehman(Vector3 seat, const TextureBank& textures, bool copy = false);
    AbilityList& Abilities() override { return abilities_; }
    int DialogueStart(const DialogueContext& ctx) const override;

protected:
    void Think(float dt) override;

private:
    void BuildDialogue();
    AbilityList abilities_;
    int dejaVuNode_ = 0;
    enum Activity { Listen, TurnBack, LeanToNeighbour, RaiseHand, LeanBack, Laugh };
};

// Fahad Ahmed: calm and composed. Arms crossed, checks his watch, lives for tea.
class FahadAhmed : public NPC, public Playable {
public:
    FahadAhmed(Vector3 seat, const TextureBank& textures, bool copy = false);
    AbilityList& Abilities() override { return abilities_; }
    // Only while he is in the room and not mid-walk.
    bool CanPossess() const override { return tea_ == Tea::Waiting || tea_ == Tea::Back; }
    bool HadTea() const { return tea_ == Tea::Back; }
    void CompleteTeaRun();   // you took him to the canteen yourself
    void OnLoopFlag(const std::string& flag) override;
    int DialogueStart(const DialogueContext& ctx) const override;
    bool CanTalk() const override { return visible_; }

    // How far the classroom door should be open (0..1): he opens it on his way.
    float DoorOpen() const;

    // When he leaves for chai and comes back (minutes after 11:00).
    static constexpr float LeaveAt = 3.4f;
    static constexpr float BackAt = 5.9f;

protected:
    void Think(float dt) override;
    void DrawProps(Renderer& r) const override;

private:
    enum Activity { Composed, CheckWatch, SipTea, LookAround };
    enum class Tea { Waiting, Leaving, Away, Returning, Back };

    void BuildDialogue();
    AbilityList abilities_;
    bool TeaRun(float dt);   // true while the tea run controls him

    Vector3 seat_;
    Tea tea_ = Tea::Waiting;
    size_t pathIndex_ = 0;
    int walkingNode_ = 0, afterTeaNode_ = 0;
    bool skipTea_ = false;
};

// Sami Munir: always writing notes, looks up at the professor, sometimes asks questions.
class SamiMunir : public NPC, public Playable {
public:
    SamiMunir(Vector3 seat, const TextureBank& textures, bool copy = false);
    AbilityList& Abilities() override { return abilities_; }
    void OnLoopFlag(const std::string& flag) override;
    int DialogueStart(const DialogueContext& ctx) const override;

protected:
    void Think(float dt) override;
    void DrawProps(Renderer& r) const override;

private:
    enum Activity { Write, LookUp, FlipPage, AdjustCap, RaiseHand };
    void BuildDialogue();
    AbilityList abilities_;
    Vector3 seat_;
    int wonBetNode_ = 0;
    bool closed_ = false;
    float pageFlip_ = 0.0f;
};
