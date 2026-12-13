#pragma once
// One running conversation between you and an NPC: shows the NPC's line
// letter by letter, lists your available answers and applies their effects
// (trust, remembered facts, journal entries).
#include "dialogue/Dialogue.h"

#include <string>
#include <vector>

class NPC;
class Journal;

class Conversation {
public:
    Conversation(NPC& npc, Journal& journal, int loop, float minute);
    ~Conversation();
    Conversation(const Conversation&) = delete;
    Conversation& operator=(const Conversation&) = delete;

    void Update(float dt, float minute);
    void Choose(int index);            // 0-based, among the visible choices
    void SkipReveal() { reveal_ = 1e6f; }

    bool Finished() const { return finished_; }
    bool Revealing() const;
    const NPC& Speaker() const { return npc_; }
    std::string VisibleLine() const;
    std::vector<std::string> ChoiceTexts() const;

private:
    void Enter(int node);
    DialogueContext Context() const;

    NPC& npc_;
    Journal& journal_;
    int loop_;
    float minute_;
    int node_ = 0;
    float reveal_ = 0.0f;              // letters shown so far
    std::vector<int> visible_;         // indexes of the choices you may pick
    bool finished_ = false;
};
