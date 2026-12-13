#include "gameplay/Puzzles.h"

#include "actors/Cast.h"
#include "actors/Professor.h"
#include "gameplay/Reactions.h"
#include "gameplay/Sandbox.h"
#include "loop/LoopManager.h"
#include "world/Classroom.h"
#include "world/Fixtures.h"

void Puzzle::Solve(World& world, const std::string& journalText)
{
    if (world.Learn("puzzle-" + key_, journalText)) world.Toast("Puzzle solved: " + title_);
}

void ClueHuntPuzzle::OnEvent(const GameEvent& e, World& world)
{
    if (e.type != EventType::ClueDecoded || e.id != clueId_) return;
    Solve(world, text_);
    if (world.Knows("clue-fan") && world.Knows("clue-screen") && world.Knows("clue-desk")) {
        world.Learn("clues-all", "All three clues: \"07\", \"BREAK IT\", \"IT WATCHES FROM THE WALL\". The clock on the "
                                 "wall. 11:07. Break it... but not while anyone is paying attention.");
    }
}

void StoppedClockPuzzle::OnEvent(const GameEvent& e, World& world)
{
    if (e.type != EventType::ClockBroken) return;

    // Breaking the clock always bends time: the marker now drops two minutes later.
    world.loop.Extend(2.0f);
    world.Learn("clock-bends", "When the clock breaks, the loop stretches: the marker falls at 11:12 instead of 11:10.");

    const float m = world.Minute();
    const bool rightMinute = m >= 7.0f && m < 8.0f;
    const bool covered = world.chatterSeconds > 0.0f || world.cast.GetProfessor().Distracted();
    if (rightMinute && covered) {
        Solve(world, "Smashed the clock at 11:07 while nobody was watching. A tiny brass key fell out of it. The clock "
                     "was holding something.");
        world.sandbox.Spawn(MakeBrassKey(world.classroom.Clock().Centre()));
    } else if (rightMinute) {
        world.reactions.Say("The Professor", "I SAW that. Everyone saw that. Sit. Down.", 3.5f, true);
        world.Toast("Right minute, but the whole class was watching. Cover it up somehow.");
        world.chaos.Add(15.0f);
    } else {
        world.Toast("The clock is smashed... but nothing else happened. Wrong minute?");
    }
}

PuzzleManager::PuzzleManager()
{
    puzzles_.push_back(std::make_unique<ClueHuntPuzzle>(
        "fan", "The Blade", "With the fans off (Fahad), Sami read the writing under the blade: \"07\"."));
    puzzles_.push_back(std::make_unique<ClueHuntPuzzle>(
        "screen", "Ghost on the Screen", "With the projector off (Fahad), Sami read the screen: \"IT WATCHES FROM THE WALL\"."));
    puzzles_.push_back(std::make_unique<ClueHuntPuzzle>(
        "desk", "Under the Bench", "Abdur shoved the window-side bench; Sami read the scratch under it: \"BREAK IT\"."));
    puzzles_.push_back(std::make_unique<StoppedClockPuzzle>());
}

void PuzzleManager::OnEvent(const GameEvent& e, World& world)
{
    for (auto& p : puzzles_) p->OnEvent(e, world);
}

int PuzzleManager::SolvedCount(const World& world) const
{
    int n = 0;
    for (const auto& p : puzzles_) n += p->Solved(world) ? 1 : 0;
    return n;
}
