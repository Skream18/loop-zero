#pragma once
// Puzzles listen to game events and decide when they are solved.
// Solved puzzles are remembered forever (in the journal), so every loop
// builds on the last. PuzzleManager owns them all (composition).
#include "gameplay/World.h"

#include <memory>
#include <string>
#include <vector>

class Puzzle {
public:
    Puzzle(std::string key, std::string title) : key_(std::move(key)), title_(std::move(title)) {}
    virtual ~Puzzle() = default;

    virtual void OnEvent(const GameEvent& e, World& world) = 0;
    bool Solved(const World& world) const { return world.Knows("puzzle-" + key_); }
    const std::string& Title() const { return title_; }

protected:
    void Solve(World& world, const std::string& journalText);

private:
    std::string key_;
    std::string title_;
};

// Find and decode one hidden clue (needs Sami + whoever reveals it).
class ClueHuntPuzzle : public Puzzle {
public:
    ClueHuntPuzzle(std::string clueId, std::string title, std::string journalText)
        : Puzzle("clue-hunt-" + clueId, std::move(title)), clueId_(std::move(clueId)), text_(std::move(journalText)) {}
    void OnEvent(const GameEvent& e, World& world) override;

private:
    std::string clueId_;
    std::string text_;
};

// "07" + "BREAK IT" + "IT WATCHES FROM THE WALL": smash the clock at 11:07
// while the class is too noisy (or the professor too distracted) to notice.
class StoppedClockPuzzle : public Puzzle {
public:
    StoppedClockPuzzle() : Puzzle("stopped-clock", "The Stopped Clock") {}
    void OnEvent(const GameEvent& e, World& world) override;
};

class PuzzleManager : public EventListener {
public:
    PuzzleManager();
    void OnEvent(const GameEvent& e, World& world) override;
    int SolvedCount(const World& world) const;
    int Count() const { return static_cast<int>(puzzles_.size()); }

private:
    std::vector<std::unique_ptr<Puzzle>> puzzles_;
};
