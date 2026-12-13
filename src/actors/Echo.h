#pragma once
// The second "you": an echo of yourself that sits at the back of the room
// once the loop starts breaking. In Horror mode, a dark version hunts you.
#include "actors/NPC.h"

class Echo : public NPC {
public:
    Echo(Vector3 seat, const TextureBank& textures, bool dark);

    void StartHunt();                        // Horror: walk towards the player
    bool Hunting() const { return hunting_; }
    bool Caught() const;                     // close enough to grab you
    bool CanTalk() const override { return visible_ && !hunting_; }

protected:
    void Think(float dt) override;

private:
    void BuildDialogue();
    bool hunting_ = false;
};
