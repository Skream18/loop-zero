#pragma once
// Data for conversations: a tree of nodes (what the NPC says) connected by
// choices (what you can answer). Choices can be hidden behind conditions,
// for example "only if you learned something in an earlier loop".
#include <functional>
#include <string>
#include <vector>

class Journal;

// Everything a condition may look at.
struct DialogueContext {
    int loop = 1;
    float minute = 0.0f;           // minutes since 11:00
    int trust = 0;                 // this NPC's trust in you, this loop
    const Journal* journal = nullptr;

    bool Knows(const std::string& key) const;   // remembered across loops
    bool Flag(const std::string& flag) const;   // set earlier in this loop
};

using Condition = std::function<bool(const DialogueContext&)>;

struct DialogueChoice {
    std::string text;
    int next = -1;                 // node to go to, -1 = end the conversation
    int trust = 0;                 // change in the NPC's trust
    std::string remember;          // fact you keep forever (journal key)
    std::string journal;           // journal entry written when you learn it
    Condition condition;           // empty = always available
    std::string loopFlag;          // set for the rest of this loop (e.g. "released-abdur")
};

struct DialogueNode {
    std::string line;
    std::vector<DialogueChoice> choices;
};

class DialogueTree {
public:
    int Add(DialogueNode node)
    {
        nodes_.push_back(std::move(node));
        return static_cast<int>(nodes_.size()) - 1;
    }
    const DialogueNode& Node(int id) const { return nodes_.at(static_cast<size_t>(id)); }
    DialogueNode& Edit(int id) { return nodes_.at(static_cast<size_t>(id)); }
    bool Empty() const { return nodes_.empty(); }

private:
    std::vector<DialogueNode> nodes_;
};

// Small helpers to keep the dialogue scripts readable.
inline DialogueChoice End(std::string text, int trust = 0) { return {std::move(text), -1, trust, {}, {}, {}, {}}; }
inline DialogueChoice Go(std::string text, int next, int trust = 0) { return {std::move(text), next, trust, {}, {}, {}, {}}; }
inline DialogueChoice Mark(DialogueChoice choice, std::string flag)
{
    choice.loopFlag = std::move(flag);
    return choice;
}
inline DialogueChoice If(Condition c, DialogueChoice choice)
{
    choice.condition = std::move(c);
    return choice;
}
inline DialogueChoice Learn(DialogueChoice choice, std::string key, std::string journal)
{
    choice.remember = std::move(key);
    choice.journal = std::move(journal);
    return choice;
}
