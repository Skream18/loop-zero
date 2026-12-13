#include "modes/GameMode.h"

#include "actors/Cast.h"
#include "actors/Echo.h"
#include "actors/NPC.h"
#include "gameplay/Reactions.h"
#include "gameplay/Sandbox.h"
#include "loop/Journal.h"
#include "loop/LoopManager.h"
#include "raymath.h"

#include <algorithm>

// ====================================================================== Story
std::string StoryMode::Objective(const World& w) const
{
    if (w.Knows("ending-story")) return "New semester. Something else is holding on now.";
    if (!w.journal.Unlocked()) return "Attend the lecture.";
    if (!w.Knows("puzzle-stopped-clock")) return "Find out what is holding this moment. Switch between your classmates.";
    if (!w.Knows("secret-the-professor")) return "The brass key opens something. Learn what everyone is holding on to.";
    return "In ONE loop: release Abdur, Fahad and Sami. Then ask the professor to finish.";
}

std::string StoryMode::NextHint(const World& w) const
{
    if (!w.Knows("power-encapsulation") && w.Loop() >= 2) return "Hint: listen to the lecture again. Understanding it might change things.";
    if (!w.Knows("clue-fan")) return "Hint: something is written under a ceiling fan blade. Fahad (2) controls the switchboard by the door.";
    if (!w.Knows("clue-screen")) return "Hint: with the projector off, the screen might show more. Sami (3) can decode faint writing.";
    if (!w.Knows("clue-desk")) return "Hint: Abdur (1) can shove the window-side bench in row 6.";
    if (!w.Knows("puzzle-stopped-clock")) return "Hint: 07... BREAK IT... the wall. Fahad's time check (C) tells the exact minute. Abdur can cover the noise.";
    if (!w.Knows("secret-the-professor")) return "Hint: a tiny key fits the lectern drawer. The Constructor power (8) can keep it through a reset.";
    if (!w.Knows("secret-abdur-rehman") || !w.Knows("secret-fahad-ahmed") || !w.Knows("secret-sami-munir"))
        return "Hint: Inheritance (6) shows what someone is holding on to. Look at each classmate and use it.";
    return "Hint: release Fahad BEFORE 11:03 (he must skip his chai), then Abdur and Sami, then talk to the professor.";
}

void StoryMode::Update(float dt, World& w)
{
    // A gentle hint if you have not learned anything new for a while.
    if (w.journal.Entries().size() != lastEntries_) {
        lastEntries_ = w.journal.Entries().size();
        hintTimer_ = 75.0f;
    }
    hintTimer_ -= dt;
    if (hintTimer_ <= 0.0f && w.journal.Unlocked()) {
        hintTimer_ = 75.0f;
        w.Toast(NextHint(w));
    }
}

// ===================================================================== Horror
std::string HorrorMode::Objective(const World& w) const
{
    return w.Minute() >= 9.0f ? "RUN. Don't let it reach you." : "Don't look away for too long.";
}

void HorrorMode::Update(float, World& w)
{
    Echo& e = w.cast.GetEcho();
    if (w.Minute() >= 9.0f && !e.Hunting()) {
        e.StartHunt();
        w.Toast("Something stood up in the back row.");
    }
    if (e.Caught()) {
        w.Learn("horror-caught", "It caught me at 11:09. Everything went black, and then it was 11:00 again.");
        w.Toast("It caught you.");
        w.fadeSeconds = 1.5f;
        w.loop.ForceReset();
    }
}

// ============================================================= Chaos Sandbox
void SandboxMode::OnStart(World& w)
{
    w.loop.SetPaused(true);
    w.sandbox.SetGravityScale(0.3f);
    w.sandbox.SetPropScale(3.0f);
    w.sandbox.Give(MakeSpareMarker());
    w.Toast("Chaos Sandbox: no timer, low gravity, giant markers. R to wrestle. Go wild.");
}

void SandboxMode::Update(float, World& w)
{
    // Keep a giant marker in play.
    if (!w.sandbox.Held() && IsKeyPressed(KEY_M)) w.sandbox.Give(MakeSpareMarker());
}

std::string SandboxMode::Objective(const World&) const
{
    return TextFormat("Wrestling tournament: %d takedowns   (M: new giant marker)", wrestles_);
}

// ================================================================= Detective
void DetectiveMode::OnStart(World& w)
{
    const char* names[3] = {"Abdur Rehman", "Fahad Ahmed", "Sami Munir"};
    culprit_ = names[std::uniform_int_distribution<int>(0, 2)(rng_)];
    w.Toast("Detective: one classmate is holding the loop. Use Inheritance (6) or your instincts. K to accuse.");
    w.Learn("power-inheritance", "Detective's instinct: Inheritance (6) is unlocked from the start.");
}

std::string DetectiveMode::InheritanceReveal(const NPC& npc, const std::string&, World&)
{
    if (npc.Name() == culprit_) return "They're the one holding on. Their hands won't stop shaking.";
    // NPCs lie: sometimes an innocent one seems guilty.
    return std::uniform_int_distribution<int>(0, 99)(rng_) < 40 ? "They seem to be hiding something..." : "Not them. Just a student.";
}

bool DetectiveMode::Accuse(NPC& npc, World& w)
{
    if (npc.Name() == culprit_) {
        Win("CASE CLOSED", npc.Name() + " was holding the loop. You found them in loop " + std::to_string(w.Loop()) +
                               ". Next semester, it will be someone else.");
    } else {
        w.Toast("Wrong. " + npc.Name() + " is innocent... and the loop punishes you for it.");
        w.loop.ForceReset();
    }
    return true;
}

std::string DetectiveMode::Objective(const World&) const
{
    return "Find who is holding the loop. Look at them and press K to accuse. No hints. Some people lie.";
}

// ================================================================= Exam Rush
namespace {
const QuizQuestion kQuiz[] = {
    {"Which function runs when an object is destroyed?", {"Constructor", "Destructor", "Getter"}, 1},
    {"Hiding data behind methods is called...", {"Encapsulation", "Inheritance", "Recursion"}, 0},
    {"A child class getting its parent's members is...", {"Polymorphism", "Composition", "Inheritance"}, 2},
    {"One call, many behaviours (virtual functions) is...", {"Polymorphism", "Encapsulation", "Abstraction"}, 0},
    {"A class with a pure virtual function is...", {"Final", "Abstract", "Static"}, 1},
    {"Which smart pointer owns an object alone?", {"shared_ptr", "weak_ptr", "unique_ptr"}, 2},
    {"In C++, 'virtual ~Base()' prevents...", {"Leaks when deleting via a base pointer", "Copying", "Inheritance"}, 0},
    {"A HAS-A relationship is called...", {"Inheritance", "Composition", "Overloading"}, 1},
};
} // namespace

void ExamRushMode::OnStart(World& w)
{
    w.Toast("Exam Rush: each loop is shorter. Answer OOP questions (1-3) to buy time.");
}

void ExamRushMode::OnLoopReset(World& w, int loop)
{
    w.loop.SetLoopLength(std::max(3.0f, 10.0f - static_cast<float>(loop - 1)));
    nextQuiz_ = 0.6f;
    quizOpen_ = false;
}

void ExamRushMode::Update(float, World& w)
{
    if (!quizOpen_ && w.Minute() >= nextQuiz_) {
        quiz_ = kQuiz[static_cast<size_t>(asked_) % (sizeof(kQuiz) / sizeof(kQuiz[0]))];
        ++asked_;
        quizOpen_ = true;
    }
    if (score_ >= 8)
        Win("EXAM PASSED", "Eight correct answers. You scored an A in Object-Oriented Programming... in loop " +
                               std::to_string(w.Loop()) + ". The professor finally lets you go.");
}

void ExamRushMode::Answer(int index, World& w)
{
    if (!quizOpen_) return;
    quizOpen_ = false;
    nextQuiz_ = w.Minute() + 1.2f;
    if (index == quiz_.correct) {
        ++score_;
        w.loop.Extend(1.0f);
        w.Toast("Correct! +1 minute.");
    } else {
        w.loop.Skip(0.5f);
        w.Toast("Wrong: \"" + quiz_.answers[quiz_.correct] + "\". -30 seconds.");
    }
}

std::string ExamRushMode::Objective(const World& w) const
{
    return TextFormat("Score %d / 8   -   this loop lasts %d minutes", score_, static_cast<int>(w.loop.Clock().LoopLength()));
}

// ================================================================== Impostor
void ImpostorMode::PickImpostor(World& w)
{
    w.cast.SetImpostor(std::uniform_int_distribution<int>(0, 2)(rng_));
}

void ImpostorMode::OnStart(World& w)
{
    PickImpostor(w);
    w.cast.Rebuild();
    w.Toast("Impostor: one classmate is a copy. Something small is wrong with them. K to accuse.");
}

void ImpostorMode::OnLoopReset(World& w, int)
{
    PickImpostor(w);
    w.cast.Rebuild();
}

bool ImpostorMode::Accuse(NPC& npc, World& w)
{
    const char* names[3] = {"Abdur Rehman", "Fahad Ahmed", "Sami Munir"};
    const int i = w.cast.Impostor();
    if (i >= 0 && npc.Name() == names[i]) {
        Win("COPY FOUND", "The " + npc.Name() + " in seat " + std::to_string(i + 1) +
                              " was a copy. The real one was outside the loop all along. Wrong guesses: " + std::to_string(wrong_));
    } else {
        ++wrong_;
        npc.Startle(2.0f);
        w.Toast("That's the real " + npc.Name() + ". They look offended.");
        w.chaos.Add(20.0f);
    }
    return true;
}

std::string ImpostorMode::Objective(const World&) const
{
    return "Spot the copy before 11:10. Compare them with how they normally look. K to accuse.";
}

// ==================================================================== factory
const std::vector<ModeInfo>& AllModes()
{
    static const std::vector<ModeInfo> modes = {
        {"Story", "The full mystery, with gentle hints. Find out what is holding the lecture, and end it."},
        {"Horror", "Dim lights. A silent professor with no face. Classmates who turn when you look away. "
                   "Something hunts you at minute 9."},
        {"Chaos Sandbox", "No objective, no timer. Low gravity, giant markers and wrestling tournaments."},
        {"Detective", "No hints, lying classmates, and a random culprit each semester. Accuse the right one."},
        {"Exam Rush", "Every loop is shorter. Answer OOP quiz questions to buy extra time."},
        {"Impostor", "One classmate is a copy. Spot the difference before the reset."},
    };
    return modes;
}

std::unique_ptr<GameMode> MakeMode(int index)
{
    switch (index) {
    case 1: return std::make_unique<HorrorMode>();
    case 2: return std::make_unique<SandboxMode>();
    case 3: return std::make_unique<DetectiveMode>();
    case 4: return std::make_unique<ExamRushMode>();
    case 5: return std::make_unique<ImpostorMode>();
    default: return std::make_unique<StoryMode>();
    }
}
