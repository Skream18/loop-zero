#include "gameplay/Ability.h"

#include "actors/Cast.h"
#include "actors/Professor.h"
#include "actors/Students.h"
#include "audio/AudioManager.h"
#include "gameplay/Reactions.h"
#include "gameplay/Sandbox.h"
#include "loop/Journal.h"
#include "loop/LoopManager.h"
#include "raymath.h"
#include "world/Classroom.h"
#include "world/SeatRow.h"

#include <cstdio>

namespace {
constexpr Vector3 DoorPoint{5.7f, 0.0f, 3.4f};
constexpr Vector3 SwitchboardPoint{5.9f, 0.0f, 2.35f};

float FlatDistance(Vector3 a, Vector3 b) { return Vector2Distance({a.x, a.z}, {b.x, b.z}); }
} // namespace

// ------------------------------------------------------------------- Abdur
bool DistractAbility::Use(World& world, NPC& user)
{
    world.reactions.Say(user.Name(), "SIR! Sir, sir, sir. Quick question. Is a class a kind of object, or...", 3.5f, true);
    world.cast.GetProfessor().Distract(user.HeadPosition(), 14.0f);
    world.chaos.Add(5.0f);
    world.Emit({EventType::Distraction, "professor", &user});
    return true;
}

bool ChatterAbility::Use(World& world, NPC& user)
{
    world.cast.StartChatter(14.0f);
    world.chatterSeconds = 14.0f;
    world.reactions.Say(user.Name(), "Guys. GUYS. Did you hear what happened in the canteen?", 3.0f, true);
    world.chaos.Add(8.0f);
    world.Emit({EventType::Chatter, "class", &user});
    return true;
}

bool ShoveAbility::Use(World& world, NPC& user)
{
    SeatRow* row = world.classroom.NearestRow(world.ActorFeet(), 1.1f);
    if (!row) {
        world.Toast("Nothing to shove here. Stand next to a bench.");
        return false;
    }
    Vector3 dir = Vector3Subtract(row->Centre(), world.ActorFeet());
    dir.y = 0;
    // Benches slide along their length or straight back, whichever you push more.
    dir = std::fabs(dir.x) > std::fabs(dir.z) ? Vector3{dir.x > 0 ? 1.0f : -1.0f, 0, 0} : Vector3{0, 0, dir.z > 0 ? 1.0f : -1.0f};
    row->Shove(dir);
    world.chaos.Add(10.0f);
    world.Emit({EventType::Shove, "bench", &user});
    return true;
}

// ------------------------------------------------------------------- Fahad
bool TeaRunAbility::Use(World& world, NPC& user)
{
    if (FlatDistance(world.ActorFeet(), DoorPoint) > 1.8f) {
        world.Toast("Fahad needs to be at the door to go for chai.");
        return false;
    }
    auto* fahad = dynamic_cast<FahadAhmed*>(&user);
    if (fahad && fahad->HadTea()) {
        world.Toast("He already had his chai this loop.");
        return false;
    }
    if (fahad) fahad->CompleteTeaRun();
    if (world.audio) world.audio->Play(Sfx::DoorCreak, {6.0f, 1.0f, 3.4f}, 0.9f);
    world.fadeSeconds = 2.0f;
    world.loop.Skip(1.0f);
    world.sandbox.Give(MakeSpareMarker());
    world.Toast("Back from the canteen with chai... and a spare marker the canteen uncle handed over.");
    world.Learn("got-marker", "Fahad can bring a spare marker back from the canteen. I can write on the board with it.");
    world.Emit({EventType::TeaRun, "canteen", &user});
    return true;
}

bool SwitchboardAbility::Use(World& world, NPC&)
{
    if (FlatDistance(world.ActorFeet(), SwitchboardPoint) > 1.6f) {
        world.Toast("The switchboard is on the wall next to the door.");
        return false;
    }
    world.wantSwitchMenu = true;
    if (world.audio) world.audio->PlayUi(Sfx::SwitchClick, 0.6f, 1.2f);
    return true;
}

bool TimeCheckAbility::Use(World& world, NPC&)
{
    const float m = world.Minute();
    const int sec = static_cast<int>((m - static_cast<int>(m)) * 60.0f);
    const float end = world.loop.Clock().LoopLength();
    char buf[160];
    std::snprintf(buf, sizeof(buf), "Fahad's watch: 11:%02d:%02d. The marker drops at 11:%02d.", static_cast<int>(m), sec,
                  static_cast<int>(end));
    world.Toast(buf);
    world.Learn("time-check", "Fahad's watch is exact to the second. Useful when something has to happen at a precise minute.");
    return true;
}

// -------------------------------------------------------------------- Sami
bool NotesAbility::Use(World& world, NPC&)
{
    if (world.lastLecture.empty()) {
        world.Toast("Nothing worth writing down yet.");
        return false;
    }
    world.journal.Add(world.Loop(), world.Time(), "Sami's notes: \"" + world.lastLecture + "\"", true);
    world.Toast("Sami writes it down. (Saved in your journal.)");
    return true;
}

bool DecodeAbility::Use(World& world, NPC& user)
{
    Clue* clue = world.sandbox.ClueInView(world);
    if (!clue) {
        world.Toast("Sami squints... nothing to read here.");
        return false;
    }
    if (!clue->Readable(world)) {
        world.Toast(clue->Hint());
        return false;
    }
    world.Toast("Sami reads: \"" + clue->Text() + "\"");
    world.Learn("clue-" + clue->Id(), "Sami decoded " + clue->Where() + ": \"" + clue->Text() + "\"");
    world.Emit({EventType::ClueDecoded, clue->Id(), &user});
    return true;
}

bool AskQuestionAbility::Use(World& world, NPC& user)
{
    static const float topics[] = {1.0f, 2.6f, 3.8f, 4.6f, 5.4f, 7.2f};
    const float now = world.Minute();
    for (float t : topics) {
        if (t > now + 0.05f) {
            world.reactions.Say(user.Name(), "Sir, sorry, can you explain the next part? I think I'm ready for it.", 3.0f, true);
            world.loop.Skip(t - now);
            world.Emit({EventType::AskedQuestion, "topic", &user});
            return true;
        }
    }
    world.Toast("There is nothing left to skip to. The destructor is next.");
    return false;
}
