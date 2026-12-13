#include "gameplay/Reactions.h"

#include "actors/NPC.h"

#include <vector>

namespace {
const char* Prof = "The Professor";
const char* Abdur = "Abdur Rehman";
const char* Sami = "Sami Munir";
const char* Fahad = "Fahad Ahmed";
} // namespace

void Reactions::Say(const std::string& speaker, const std::string& text, float seconds, bool force)
{
    if (!force && time_ > 0.0f) return;
    line_ = {0.0f, seconds, speaker, text};
    time_ = seconds;
}

void Reactions::Update(float dt)
{
    time_ -= dt;
    cooldown_ -= dt;
}

const char* Reactions::Pick(std::initializer_list<const char*> options)
{
    std::vector<const char*> v(options);
    return v[std::uniform_int_distribution<size_t>(0, v.size() - 1)(rng_)];
}

void Reactions::OnEvent(const GameEvent& e, World&)
{
    if (cooldown_ > 0.0f && e.type != EventType::Wrestle && e.type != EventType::ClockBroken) return;
    cooldown_ = 4.0f;
    switch (e.type) {
    case EventType::Throw:
        Say(Prof, Pick({"Whoever is throwing things: I can see you.", "This is a university, not a cricket ground.",
                        "Paper planes. Really. In an OOP lecture."}));
        break;
    case EventType::HitPerson:
        Say(e.who ? e.who->Name() : Abdur, Pick({"OW! Who threw that?!", "Hey! Watch it!", "...Seriously?"}), 3.0f, true);
        break;
    case EventType::Wrestle:
        Say(Abdur, Pick({"FIGHT! FIGHT! FIGHT!", "WWE in room 3! Somebody film this!"}), 3.0f, true);
        break;
    case EventType::ClockBroken:
        Say(Prof, "Was that... my CLOCK?!", 3.5f, true);
        break;
    case EventType::Chatter:
        Say(Prof, Pick({"Quiet, please! This WILL be on the exam.", "Excuse me. Back row. QUIET."}));
        break;
    case EventType::PowerChanged:
        if (e.id == "Lights") Say(Sami, "Hey! I can't see my notes!");
        else if (e.id == "Projector") Say(Prof, "Who turned off the projector? ...Fahad?");
        else if (e.id == "Fans") Say(Abdur, "Bro, who killed the fans? It's forty degrees outside!");
        else Say(Prof, "Is it just me, or is it getting warm in here?");
        break;
    case EventType::BoardWritten:
        Say(Prof, Pick({"Who wrote on my board?", "Very funny. Whoever did that, see me after class."}));
        break;
    case EventType::Sleep:
        Say(Sami, "Are you... sleeping? In this lecture?");
        break;
    case EventType::Shove:
        Say(Abdur, "Bro, the desks! You can't just move the desks!");
        break;
    case EventType::Distraction:
        Say(Prof, "Yes, Abdur. What is it NOW?", 3.0f, true);
        break;
    case EventType::AskedQuestion:
        Say(Prof, "Good question, Sami. That brings us neatly to the next topic.", 3.5f, true);
        break;
    case EventType::TeaRun:
        Say(Abdur, "Fahad's back! Did you bring me one? ...No? Wow.");
        break;
    case EventType::ChaosPeak:
    case EventType::ClueDecoded:
    case EventType::PlaneThroughWall:
        break;
    }
    (void)Fahad;
}
