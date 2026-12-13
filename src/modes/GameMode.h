#pragma once
// Game modes (Strategy pattern). The Game asks its mode how things should
// behave: loop length, hints, lighting, gravity, what counts as winning.
// Each mode overrides only what it changes.
#include "gameplay/World.h"

#include <memory>
#include <random>
#include <string>
#include <vector>

class NPC;

struct QuizQuestion {
    std::string question;
    std::string answers[3];
    int correct;
};

class GameMode {
public:
    virtual ~GameMode() = default;

    virtual const char* Name() const = 0;
    virtual std::string SaveFile() const { return ""; }            // "" = nothing is saved
    virtual void OnStart(World& /*w*/) {}
    virtual void OnLoopReset(World& /*w*/, int /*loop*/) {}
    virtual void Update(float /*dt*/, World& /*w*/) {}

    // Behaviour switches.
    virtual bool Horror() const { return false; }
    virtual bool ShowHints() const { return true; }
    virtual bool StoryEnding() const { return false; }             // the destructor finale
    virtual float LightLevel() const { return 1.0f; }
    virtual std::string Objective(const World& w) const = 0;

    // Inheritance can be lied to (Detective).
    virtual std::string InheritanceReveal(const NPC& /*npc*/, const std::string& truth, World& /*w*/) { return truth; }
    // Accuse (K) someone. Returns true if the mode used the key.
    virtual bool Accuse(NPC& /*npc*/, World& /*w*/) { return false; }
    virtual bool UsesAccuse() const { return false; }

    // Exam Rush quiz.
    const QuizQuestion* PendingQuiz() const { return quizOpen_ ? &quiz_ : nullptr; }
    virtual void Answer(int /*index*/, World& /*w*/) {}

    // Winning ends the session with an ending card.
    bool Won() const { return won_; }
    const std::string& WinTitle() const { return winTitle_; }
    const std::string& WinText() const { return winText_; }

protected:
    void Win(const std::string& title, const std::string& text)
    {
        won_ = true;
        winTitle_ = title;
        winText_ = text;
    }

    bool won_ = false;
    std::string winTitle_, winText_;
    bool quizOpen_ = false;
    QuizQuestion quiz_{};
    std::mt19937 rng_{std::random_device{}()};
};

// The full mystery, with gentle hints.
class StoryMode : public GameMode {
public:
    const char* Name() const override { return "Story"; }
    std::string SaveFile() const override { return "period_zero.sav"; }
    bool StoryEnding() const override { return true; }
    void Update(float dt, World& w) override;
    std::string Objective(const World& w) const override;

private:
    std::string NextHint(const World& w) const;
    float hintTimer_ = 40.0f;
    size_t lastEntries_ = 0;
};

// Dim lights, a silent faceless professor, classmates who move when unseen,
// and something that hunts you at minute 9.
class HorrorMode : public GameMode {
public:
    const char* Name() const override { return "Horror"; }
    std::string SaveFile() const override { return "period_zero_horror.sav"; }
    bool Horror() const override { return true; }
    bool StoryEnding() const override { return true; }
    float LightLevel() const override { return 0.12f; }
    void Update(float dt, World& w) override;
    std::string Objective(const World& w) const override;
};

// No objective, no timer: low gravity, giant markers, wrestling tournaments.
class SandboxMode : public GameMode {
public:
    const char* Name() const override { return "Chaos Sandbox"; }
    bool ShowHints() const override { return false; }
    void OnStart(World& w) override;
    void Update(float dt, World& w) override;
    std::string Objective(const World& w) const override;

    void CountWrestle() { ++wrestles_; }

private:
    int wrestles_ = 0;
};

// No hints, lying NPCs, a random culprit each semester.
class DetectiveMode : public GameMode {
public:
    const char* Name() const override { return "Detective"; }
    std::string SaveFile() const override { return "period_zero_detective.sav"; }
    bool ShowHints() const override { return false; }
    void OnStart(World& w) override;
    std::string InheritanceReveal(const NPC& npc, const std::string& truth, World& w) override;
    bool Accuse(NPC& npc, World& w) override;
    bool UsesAccuse() const override { return true; }
    std::string Objective(const World& w) const override;

private:
    std::string culprit_;
};

// Loops shrink every time; OOP quiz questions buy extra time.
class ExamRushMode : public GameMode {
public:
    const char* Name() const override { return "Exam Rush"; }
    bool ShowHints() const override { return false; }
    void OnStart(World& w) override;
    void OnLoopReset(World& w, int loop) override;
    void Update(float dt, World& w) override;
    void Answer(int index, World& w) override;
    std::string Objective(const World& w) const override;

private:
    float nextQuiz_ = 0.6f;   // loop minute of the next question
    int score_ = 0;
    int asked_ = 0;
};

// One classmate is a copy. Spot it before the reset.
class ImpostorMode : public GameMode {
public:
    const char* Name() const override { return "Impostor"; }
    bool ShowHints() const override { return false; }
    void OnStart(World& w) override;
    void OnLoopReset(World& w, int loop) override;
    bool Accuse(NPC& npc, World& w) override;
    bool UsesAccuse() const override { return true; }
    std::string Objective(const World& w) const override;

private:
    void PickImpostor(World& w);
    int wrong_ = 0;
};

// Menu information + factory.
struct ModeInfo {
    const char* name;
    const char* blurb;
};
const std::vector<ModeInfo>& AllModes();
std::unique_ptr<GameMode> MakeMode(int index);
