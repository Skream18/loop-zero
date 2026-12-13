#pragma once
// The three classmates. Each one overrides Think() with its own personality.
#include "actors/NPC.h"

// Abdur Rehman: can't stay quiet. Turns round, chats, interrupts, laughs at his own jokes.
class AbdurRehman : public NPC {
public:
    AbdurRehman(Vector3 seat, const TextureBank& textures);

protected:
    void Think(float dt) override;

private:
    enum Activity { Listen, TurnBack, LeanToNeighbour, RaiseHand, LeanBack, Laugh };
};

// Fahad Ahmed: calm and composed. Arms crossed, checks his watch, lives for tea.
class FahadAhmed : public NPC {
public:
    FahadAhmed(Vector3 seat, const TextureBank& textures);

protected:
    void Think(float dt) override;
    void DrawProps(Renderer& r) const override;

private:
    enum Activity { Composed, CheckWatch, SipTea, LookAround };
    Vector3 seat_;
};

// Sami Munir: always writing notes, looks up at the professor, sometimes asks questions.
class SamiMunir : public NPC {
public:
    SamiMunir(Vector3 seat, const TextureBank& textures);

protected:
    void Think(float dt) override;
    void DrawProps(Renderer& r) const override;

private:
    enum Activity { Write, LookUp, FlipPage, AdjustCap, RaiseHand };
    Vector3 seat_;
    float pageFlip_ = 0.0f;
};
