#include "dialogue/Conversation.h"

#include "actors/NPC.h"
#include "loop/Journal.h"

#include <algorithm>
#include <cstdio>

namespace {
constexpr float LettersPerSecond = 55.0f;

std::string TimeText(float minute)
{
    char buf[8];
    std::snprintf(buf, sizeof(buf), "11:%02d", static_cast<int>(minute));
    return buf;
}
} // namespace

bool DialogueContext::Knows(const std::string& key) const
{
    return journal && journal->Knows(key);
}

bool DialogueContext::Flag(const std::string& flag) const
{
    return journal && journal->HasLoopFlag(flag);
}

Conversation::Conversation(NPC& npc, Journal& journal, int loop, float minute)
    : npc_(npc), journal_(journal), loop_(loop), minute_(minute)
{
    npc_.SetTalkingToPlayer(true);
    Enter(npc_.DialogueStart(Context()));
}

Conversation::~Conversation()
{
    npc_.SetTalkingToPlayer(false);
    npc_.SetSpeaking(false);
}

DialogueContext Conversation::Context() const
{
    DialogueContext c;
    c.loop = loop_;
    c.minute = minute_;
    c.trust = npc_.Trust();
    c.journal = &journal_;
    return c;
}

void Conversation::Enter(int node)
{
    if (node < 0) {
        finished_ = true;
        return;
    }
    node_ = node;
    reveal_ = 0.0f;
    visible_.clear();
    const DialogueContext ctx = Context();
    const DialogueNode& n = npc_.Dialogue().Node(node_);
    for (size_t i = 0; i < n.choices.size(); ++i) {
        if (!n.choices[i].condition || n.choices[i].condition(ctx)) visible_.push_back(static_cast<int>(i));
    }
    if (visible_.empty()) finished_ = true;
}

void Conversation::Update(float dt, float minute)
{
    minute_ = minute;
    reveal_ += dt * LettersPerSecond;
    npc_.SetSpeaking(Revealing());   // mouth moves while the words appear
}

bool Conversation::Revealing() const
{
    return reveal_ < static_cast<float>(npc_.Dialogue().Node(node_).line.size());
}

std::string Conversation::VisibleLine() const
{
    const std::string& line = npc_.Dialogue().Node(node_).line;
    const size_t n = std::min(line.size(), static_cast<size_t>(reveal_));
    return line.substr(0, n);
}

std::vector<std::string> Conversation::ChoiceTexts() const
{
    std::vector<std::string> out;
    const DialogueNode& n = npc_.Dialogue().Node(node_);
    for (int i : visible_) out.push_back(n.choices[static_cast<size_t>(i)].text);
    return out;
}

void Conversation::Choose(int index)
{
    if (finished_ || index < 0 || index >= static_cast<int>(visible_.size())) return;
    if (Revealing()) {   // first press just shows the whole line
        SkipReveal();
        return;
    }
    const DialogueChoice& c = npc_.Dialogue().Node(node_).choices[static_cast<size_t>(visible_[static_cast<size_t>(index)])];
    npc_.AddTrust(c.trust);
    if (!c.remember.empty()) journal_.AddOnce(c.remember, loop_, TimeText(minute_), c.journal);
    if (!c.loopFlag.empty()) {
        journal_.SetLoopFlag(c.loopFlag);
        npc_.OnLoopFlag(c.loopFlag);
    }
    Enter(c.next);
}
