#include "core/Game.h"

#include "actors/Cast.h"
#include "actors/Professor.h"
#include "core/LightingSystem.h"
#include "core/MeshLibrary.h"
#include "core/Renderer.h"
#include "core/TextureBank.h"
#include "dialogue/Conversation.h"
#include "entities/Player.h"
#include "gameplay/Ability.h"
#include "gameplay/CharacterSwitcher.h"
#include "gameplay/Puzzles.h"
#include "gameplay/Reactions.h"
#include "gameplay/Sandbox.h"
#include "gameplay/World.h"
#include "loop/Journal.h"
#include "loop/LectureScript.h"
#include "loop/LoopManager.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "ui/Hud.h"
#include "world/Classroom.h"
#include "world/Fixtures.h"

#include <algorithm>
#include <cmath>

namespace {
// Camera views: 0-2 match the reference photos, 3-6 frame each character,
// 7 is your own spot at the start of every loop, 8 looks up at the fan,
// 9 looks at the switchboard by the door.
struct Preset { Vector3 eye; Vector3 target; };
const Preset kPresets[] = {
    {{5.4f, 1.55f, 3.6f}, {-6.0f, 1.25f, -1.6f}},
    {{2.2f, 1.25f, -2.6f}, {-6.0f, 1.0f, 3.2f}},
    {{-0.5f, 1.45f, -3.9f}, {-1.5f, 0.9f, 4.75f}},
    {{0.9f, 1.45f, -2.35f}, {0.0f, 1.0f, -0.6f}},
    {{2.1f, 1.35f, -2.6f}, {1.15f, 1.0f, -1.5f}},
    {{4.9f, 1.4f, -0.9f}, {3.94f, 1.05f, 0.25f}},
    {{1.3f, 1.6f, -1.2f}, {3.0f, 1.4f, -4.3f}},
    {{-1.75f, 1.62f, 1.55f}, {0.6f, 1.35f, -4.6f}},
    {{-1.2f, 1.62f, -2.3f}, {-1.75f, 2.67f, -0.1f}},
    {{4.6f, 1.62f, 1.6f}, {6.0f, 1.3f, 2.35f}},
};
constexpr int kStartPreset = 7;
constexpr float kRealSecondsPerGameMinute = 60.0f;   // the loop lasts 10 real minutes
constexpr float kFastForward = 12.0f;                // holding F
constexpr float kTalkDistance = 2.6f;
const char* kStudentNames[3] = {"Abdur Rehman", "Fahad Ahmed", "Sami Munir"};
} // namespace

Game::Game(const TestOptions& options) : test_(options)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1600, 900, "PERIOD ZERO");
    SetExitKey(KEY_NULL);   // Esc is handled by us
    SetTargetFPS(144);

    meshes_    = std::make_unique<MeshLibrary>();
    lighting_  = std::make_unique<LightingSystem>();
    textures_  = std::make_unique<TextureBank>();
    // Labels are drawn into textures; make them now, not in the middle of a frame.
    for (const char* t : {"07", "BREAK IT", "IT WATCHES FROM THE WALL"}) textures_->Label(t);
    renderer_  = std::make_unique<Renderer>(*meshes_, *lighting_);
    classroom_ = std::make_unique<Classroom>(*textures_);
    cast_      = std::make_unique<Cast>(*textures_);
    player_    = std::make_unique<Player>(Vector3{0, 0, 0}, 0.0f);
    hud_       = std::make_unique<Hud>();
    script_    = std::make_unique<LectureScript>();
    sandbox_   = std::make_unique<Sandbox>(*textures_);
    reactions_ = std::make_unique<Reactions>();
    switcher_  = std::make_unique<CharacterSwitcher>();
    puzzles_   = std::make_unique<PuzzleManager>();

    // Screenshot runs must never touch the real save file.
    journal_ = std::make_unique<Journal>(test_.shotPreset >= 0 ? std::string() : std::string("period_zero.sav"));
    journal_->Load();

    loop_ = std::make_unique<LoopManager>(kRealSecondsPerGameMinute, journal_->LoopsSurvived() + 1);
    loop_->AddListener(this);              // first: let go of anyone you control
    loop_->AddListener(journal_.get());
    loop_->AddListener(cast_.get());
    loop_->AddListener(classroom_.get());
    loop_->AddListener(sandbox_.get());
    loop_->StartAt(test_.startMinute);

    world_ = std::make_unique<World>(*classroom_, *cast_, *sandbox_, *journal_, *hud_, *loop_, *player_, *reactions_, *switcher_);
    world_->AddListener(reactions_.get());
    world_->AddListener(puzzles_.get());
    world_->chaos.Set(test_.chaos);

    const BoundingBox bounds = classroom_->Bounds();
    lighting_->SetRoomBounds(bounds.min, bounds.max);

    ApplyCameraPreset(test_.shotPreset >= 0 ? test_.shotPreset : kStartPreset);
    if (test_.possess >= 0) switcher_->SwitchTo(test_.possess, *world_);
    for (char c : test_.power) {
        if (c == 'f') classroom_->SetPower(Power::Fans, false);
        if (c == 'p') classroom_->SetPower(Power::Projector, false);
        if (c == 'l') classroom_->SetPower(Power::Lights, false);
        if (c == 'a') classroom_->SetPower(Power::AC, false);
    }
    if (test_.shotPreset < 0) DisableCursor();
    if (journal_->LoopsSurvived() > 0) hud_->Toast("...11:00 again. You remember everything.");
}

Game::~Game()
{
    // Free GPU resources before the window (and its OpenGL context) goes away.
    world_.reset();
    conversation_.reset();
    sandbox_.reset();
    hud_.reset();
    player_.reset();
    cast_.reset();
    classroom_.reset();
    renderer_.reset();
    textures_.reset();
    lighting_.reset();
    meshes_.reset();
    CloseWindow();
}

void Game::ApplyCameraPreset(int index)
{
    const int count = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
    const Preset& p = kPresets[((index % count) + count) % count];
    player_->LookAt(p.eye, p.target);
}

void Game::SetCursorFree(bool free) const
{
    if (test_.shotPreset >= 0) return;
    if (free) EnableCursor(); else DisableCursor();
}

void Game::OnLoopReset(int newLoop)
{
    // Runs before the cast is rebuilt: release whoever you were controlling.
    if (switcher_->Current()) switcher_->Release(*world_);
    switcher_->Forget();
    conversation_.reset();
    overlay_ = Overlay::None;
    if (test_.shotPreset < 0) ApplyCameraPreset(kStartPreset);
    lastLineIndex_ = -1;
    oldInkRemarked_ = false;
    for (bool& b : notesDropped_) b = false;
    world_->chatterSeconds = 0.0f;
    world_->chaos.Set(0.0f);
    hud_->Toast(newLoop == 2 ? "11:00. Wait... didn't this already happen?" : "11:00. Again.");
}

void Game::Run()
{
    while (!WindowShouldClose() && !quit_) {
        if (test_.shotPreset >= 0 && runTime_ >= test_.shotDelay && frame_ > 30) {
            TakeScreenshot(TextFormat("shot_%d.png", test_.shotPreset));
            break;
        }
        const float dt = std::min(GetFrameTime(), 0.05f);
        runTime_ += dt;
        Update(dt);
        Draw();
        ++frame_;
    }
}

// ------------------------------------------------------------------ overlays
void Game::UpdateOverlay()
{
    if (overlay_ == Overlay::Journal) {
        journalScroll_ = std::max(0, journalScroll_ - static_cast<int>(GetMouseWheelMove()));
        if (IsKeyPressed(KEY_J) || IsKeyPressed(KEY_ESCAPE)) {
            overlay_ = Overlay::None;
        } else if (IsKeyPressed(KEY_N)) {
            overlay_ = Overlay::Note;
            note_.clear();
            while (GetCharPressed() > 0) {}
        }
        return;
    }
    for (int c = GetCharPressed(); c > 0; c = GetCharPressed()) {
        if (c >= 32 && c < 127 && note_.size() < 120) note_ += static_cast<char>(c);
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !note_.empty()) note_.pop_back();
    if (IsKeyPressed(KEY_ESCAPE)) overlay_ = Overlay::None;
    if (IsKeyPressed(KEY_ENTER) && !note_.empty()) {
        journal_->Add(loop_->Loop(), loop_->Clock().Text().substr(0, 5), note_, true);
        overlay_ = Overlay::None;
        hud_->Toast("Noted. This one will survive the reset.");
    }
}

void Game::UpdateDrawing()
{
    BoardCanvas& board = sandbox_->Board();
    Vector2 uv;
    const bool onBoard = board.RayToBoard(GetMouseRay(GetMousePosition(), player_->GetCamera()), uv);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && onBoard) board.BeginStroke();
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && onBoard) {
        board.AddPoint(uv);
        drewThisVisit_ = true;
    }
    if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ESCAPE)) {
        overlay_ = Overlay::None;
        SetCursorFree(false);
        if (drewThisVisit_) {
            world_->chaos.Add(6.0f);
            world_->Emit({EventType::BoardWritten, "board", switcher_->Current()});
            world_->Learn("board-writing", "I wrote on the whiteboard. Let's see if it's still there after the reset.");
        }
    }
}

void Game::UpdateSwitchMenu()
{
    const Power lines[4] = {Power::Lights, Power::Fans, Power::Projector, Power::AC};
    const char* ids[4] = {"Lights", "Fans", "Projector", "AC"};
    const int keys[4] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR};
    for (int i = 0; i < 4; ++i) {
        if (IsKeyPressed(keys[i])) {
            const bool on = !classroom_->Powered(lines[i]);
            classroom_->SetPower(lines[i], on);
            world_->chaos.Add(on ? 1.0f : 6.0f);
            if (!on) world_->Emit({EventType::PowerChanged, ids[i], switcher_->Current()});
        }
    }
    if (IsKeyPressed(KEY_X) || IsKeyPressed(KEY_ESCAPE)) overlay_ = Overlay::None;
}

// ------------------------------------------------------------- conversation
void Game::EndConversation()
{
    conversation_.reset();
    SetCursorFree(false);
}

void Game::UpdateConversation(float dt)
{
    conversation_->Update(dt, loop_->Clock().Elapsed());
    const int keys[] = {KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE};
    for (int i = 0; i < 5; ++i) {
        if (IsKeyPressed(keys[i])) conversation_->Choose(i);
    }
    if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_SPACE)) && conversation_->Revealing())
        conversation_->SkipReveal();
    if (IsKeyPressed(KEY_ESCAPE) || conversation_->Finished()) EndConversation();
}

// Who is talking right now (a reaction beats the lecture), plus lecture memories.
void Game::UpdateLecture()
{
    const bool runs = loop_->WorldRuns();
    const ScriptLine* bark = reactions_->Current();
    const ScriptLine* line = runs ? script_->LineAt(loop_->Clock().Elapsed()) : nullptr;
    const ScriptLine* speaking = bark ? bark : line;
    cast_->SetSpeaker(runs && speaking ? speaking->speaker : std::string());

    // Your writing from the last loop has come back, faintly.
    if (runs && !oldInkRemarked_ && loop_->Loop() >= 2 && sandbox_->Board().HasOldInk() && loop_->Clock().Elapsed() > 0.35f) {
        oldInkRemarked_ = true;
        reactions_->Say("The Professor", "Hm. Someone has been writing on my board... I don't remember this.", 4.0f, true);
        world_->Learn("board-faint", "What I wrote on the board in the last loop came back, faintly. The professor noticed. "
                                     "The board remembers too.");
    }

    if (!line) return;
    if (line->speaker == "The Professor") world_->lastLecture = line->text;
    const int index = static_cast<int>(line - script_->Lines().data());
    if (index == lastLineIndex_) return;
    lastLineIndex_ = index;
    if (loop_->Loop() < 2) return;   // the first time through, nothing seems strange

    const std::string time = loop_->Clock().Text().substr(0, 5);
    if (index == 0) {
        journal_->AddOnce("same-sentence", loop_->Loop(), time,
                          "\"Every object that is created must one day be destroyed.\" Word for word. Again.");
    } else if (line->text.find("Again.") != std::string::npos) {
        journal_->AddOnce("abdur-again", loop_->Loop(), time, "Abdur said \"Again.\" about the time. Does he feel it too?");
    } else if (line->text.find("cannot be destroyed") != std::string::npos) {
        journal_->AddOnce("reference", loop_->Loop(), time,
                          "As long as something holds a reference, it can't be destroyed. Is something holding on to "
                          "this lecture?");
    }
}

// --------------------------------------------------------------- sandbox acts
void Game::Wrestle()
{
    NPC* me = switcher_->Current();
    NPC* target = cast_->NearestStudent(player_->GetFeet(), 1.7f, me);
    if (!target) {
        hud_->Toast("Nobody close enough to wrestle.");
        return;
    }
    const Vector3 mid = Vector3Lerp(player_->GetFeet(), target->GetPosition(), 0.5f);
    target->Startle(3.0f);
    sandbox_->AddDust({mid.x, 0.9f, mid.z}, 3.0f);
    // Papers fly everywhere.
    for (int i = 0; i < 3; ++i) {
        auto plane = MakePaperPlane(mid);
        const float a = static_cast<float>(i) * 2.1f + loop_->Clock().Elapsed();
        plane->Launch({mid.x, 1.1f, mid.z}, {std::cos(a) * 3.0f, 3.0f, std::sin(a) * 3.0f});
        sandbox_->Spawn(std::move(plane));
    }
    world_->chaos.Add(25.0f);
    world_->Emit({EventType::Wrestle, target->Name(), target});

    // Something falls out of their pocket (once per loop each).
    const char* keys[3] = {"note-abdur", "note-fahad", "note-sami"};
    const char* texts[3] = {
        "A note in Abdur's handwriting: \"if sir drops the marker AGAIN it's NOT a dream. tell someone.\" He's been "
        "writing to himself too.",
        "A canteen receipt: \"1 chai - 11:03\". The paper is soft, like it's been folded a hundred times... yet it's "
        "dated today.",
        "A folded page from Sami's notebook: \"window-side bench, row 6 - something scratched under it??\""};
    for (int i = 0; i < 3; ++i) {
        if (target->Name() == kStudentNames[i] && !notesDropped_[i]) {
            notesDropped_[i] = true;
            sandbox_->Spawn(MakePocketNote({target->GetPosition().x, 1.0f, target->GetPosition().z}, keys[i], texts[i]));
            hud_->Toast("Something fell out of " + target->Name() + "'s pocket!");
        }
    }
}

void Game::FallAsleep()
{
    world_->fadeSeconds = 2.5f;
    loop_->Skip(1.5f);
    world_->Emit({EventType::Sleep, "sleep", switcher_->Current()});
    // A dream from an earlier loop.
    std::string dream = "You dream of a white light, and a marker falling, falling...";
    for (auto it = journal_->Entries().rbegin(); it != journal_->Entries().rend(); ++it) {
        if (it->loop < loop_->Loop() && !it->written) {
            dream = "Dream of loop " + std::to_string(it->loop) + ": " + it->text;
            break;
        }
    }
    hud_->Toast(dream, 8.0f);
}

// --------------------------------------------------------------------- input
void Game::HandleInput(float dt)
{
    World& w = *world_;
    if (overlay_ == Overlay::Drawing) { UpdateDrawing(); return; }
    if (overlay_ == Overlay::Switches) { UpdateSwitchMenu(); return; }
    if (conversation_) return;   // handled in UpdateConversation

    if (IsKeyPressed(KEY_ESCAPE)) quit_ = true;
    if (IsKeyPressed(KEY_TAB)) SetCursorFree(IsCursorHidden());
    if (journal_->Unlocked() && IsKeyPressed(KEY_J)) {
        overlay_ = Overlay::Journal;
        journalScroll_ = 0;
        journal_->MarkRead();
        return;
    }
    if (journal_->Unlocked() && IsKeyPressed(KEY_N)) {
        overlay_ = Overlay::Note;
        note_.clear();
        while (GetCharPressed() > 0) {}
        return;
    }
    if (IsKeyPressed(KEY_F9)) {
        journal_->Wipe();
        hud_->Toast("Memory wiped. Restart the game for a fresh first loop.");
    }
    if (IsKeyPressed(KEY_P)) TakeScreenshot("period_zero.png");

    const bool running = loop_->GetPhase() == LoopManager::Phase::Running;
    if (!running) return;

    // Switch character: 1 Abdur, 2 Fahad, 3 Sami, 0 yourself.
    if (IsKeyPressed(KEY_ONE)) switcher_->SwitchTo(0, w);
    if (IsKeyPressed(KEY_TWO)) switcher_->SwitchTo(1, w);
    if (IsKeyPressed(KEY_THREE)) switcher_->SwitchTo(2, w);
    if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_GRAVE)) switcher_->Release(w);

    // E: talk to someone, otherwise use what you look at.
    const bool talkPressed = IsKeyPressed(KEY_E) || (test_.autoTalk && frame_ == 20);
    if (talkPressed) {
        if (NPC* npc = cast_->TalkTarget(player_->GetCamera(), kTalkDistance)) {
            conversation_ = std::make_unique<Conversation>(*npc, *journal_, loop_->Loop(), loop_->Clock().Elapsed());
            SetCursorFree(true);
            if (conversation_->Finished()) EndConversation();
            return;
        }
        if (Interactable* it = sandbox_->Target(w)) it->Interact(w);
    }

    // Abilities of whoever you are.
    if (Playable* p = switcher_->CurrentPlayable()) {
        const int keys[3] = {KEY_Z, KEY_X, KEY_C};
        for (int i = 0; i < 3 && i < static_cast<int>(p->Abilities().size()); ++i)
            if (IsKeyPressed(keys[i])) p->Abilities()[static_cast<size_t>(i)]->TryUse(w, *switcher_->Current());
    } else if (IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_X) || IsKeyPressed(KEY_C)) {
        hud_->Toast("You have no special abilities. Switch to Abdur (1), Fahad (2) or Sami (3).");
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && IsCursorHidden()) sandbox_->Throw(w);
    if (IsKeyPressed(KEY_Q)) sandbox_->Drop(w);
    if (IsKeyPressed(KEY_R)) Wrestle();

    // Hold G to fall asleep (skips ahead, dreams of an earlier loop).
    sleepHold_ = IsKeyDown(KEY_G) ? sleepHold_ + dt : 0.0f;
    if (sleepHold_ > 1.2f) {
        sleepHold_ = 0.0f;
        FallAsleep();
    }

    if (w.wantDrawing) {
        w.wantDrawing = false;
        overlay_ = Overlay::Drawing;
        drewThisVisit_ = false;
        SetCursorFree(true);
    }
    if (w.wantSwitchMenu) {
        w.wantSwitchMenu = false;
        overlay_ = Overlay::Switches;
    }
}

void Game::Update(float dt)
{
    World& w = *world_;
    hud_->Update(dt);
    reactions_->Update(dt);

    if (overlay_ == Overlay::Journal || overlay_ == Overlay::Note) {
        UpdateOverlay();
        return;
    }
    HandleInput(dt);
    // Late requests from abilities used this frame.
    if (w.wantSwitchMenu) { w.wantSwitchMenu = false; overlay_ = Overlay::Switches; }

    const bool fast = IsKeyDown(KEY_F) && test_.shotPreset < 0 && overlay_ == Overlay::None && !conversation_;
    loop_->Update(dt, fast ? kFastForward : 1.0f);
    w.chatterSeconds = std::max(0.0f, w.chatterSeconds - dt);
    w.fadeSeconds = std::max(0.0f, w.fadeSeconds - dt);
    w.chaos.Update(dt);
    UpdateLecture();
    if (conversation_) {
        if (loop_->WorldRuns()) UpdateConversation(dt);
        else EndConversation();   // time froze mid-sentence
    }

    // When time is frozen, nothing in the room moves.
    if (loop_->WorldRuns()) {
        const float worldDt = dt * (fast ? kFastForward : 1.0f);
        classroom_->Update(worldDt);
        cast_->SetLoopMinute(loop_->Clock().Elapsed());
        cast_->Update(worldDt, player_->GetEye());
        sandbox_->Update(worldDt, w);
    }
    switcher_->Update(dt, w);
    classroom_->SetClockTime(loop_->Clock().MinutesSinceMidnight());
    classroom_->SetDoorOpen(cast_->DoorOpen());

    // Chaos boils over: the room glitches and shows you something.
    if (w.chaos.Full()) {
        classroom_->Glitch(6.0f);
        w.chaos.Set(35.0f);
        hud_->Toast("The room GLITCHES.");
        w.Learn("glitch", "When the chaos peaked, the whole room stuttered. For a second the wall clock read 11:10, and a "
                          "voice whispered: \"let go\".");
        w.Emit({EventType::ChaosPeak, "glitch"});
    }
    if (sandbox_->Held() && sandbox_->Held()->Name() == "tiny brass key") {
        w.Learn("brass-key", "The brass key from the clock is tiny, like for a drawer. The lectern has a little drawer...");
    }

    const bool locked = conversation_ || overlay_ != Overlay::None || w.fadeSeconds > 0.0f;
    if (test_.shotPreset < 0 && !locked && loop_->GetPhase() == LoopManager::Phase::Running) {
        std::vector<BoundingBox> colliders = classroom_->Colliders();
        cast_->CollectColliders(colliders);
        player_->Update(dt, colliders, classroom_->Bounds());
    }

    lighting_->SetLights(classroom_->Lights());
    lighting_->SetViewPosition(player_->GetEye());
    float freeze = loop_->FreezeAmount();
    if (classroom_->Glitching()) freeze = std::max(freeze, 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 23.0f));
    lighting_->SetFreeze(freeze);
}

void Game::Draw() const
{
    BeginDrawing();
    ClearBackground({20, 19, 18, 255});

    BeginMode3D(player_->GetCamera());
    rlDisableBackfaceCulling();       // the shader lights both sides of thin panels
    classroom_->Draw(*renderer_);
    cast_->Draw(*renderer_);
    sandbox_->Draw(*renderer_);
    rlDisableDepthMask();             // soft shadows / ink / dust blend over what's behind
    classroom_->DrawTransparent(*renderer_);
    cast_->DrawTransparent(*renderer_);
    sandbox_->DrawTransparent(*renderer_);
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
    EndMode3D();

    const World& w = *world_;
    HudState s;
    s.clockText = loop_->Clock().Text();
    s.loop = loop_->Loop();
    s.minute = loop_->Clock().Elapsed();
    const ScriptLine* bark = reactions_->Current();
    s.line = loop_->WorldRuns() ? (bark ? bark : script_->LineAt(s.minute)) : nullptr;
    s.freeze = loop_->FreezeAmount();
    s.flash = loop_->FlashAmount();
    s.fastForward = IsKeyDown(KEY_F) && loop_->WorldRuns();
    s.journalUnlocked = journal_->Unlocked();
    s.journalUnread = journal_->HasUnread();
    const NPC* npc = loop_->WorldRuns() ? cast_->LookedAt(player_->GetCamera(), 7.0f) : nullptr;
    if (npc) {
        s.lookName = npc->Name().c_str();
        s.lookRole = npc->Role().c_str();
        s.canTalk = npc->CanTalk() && Vector3Distance(npc->HeadPosition(), player_->GetEye()) < kTalkDistance + 0.3f;
    }
    s.inConversation = conversation_ != nullptr;
    s.chaos = w.chaos.Value();
    s.glitch = classroom_->Glitching();
    s.character = switcher_->Name();
    if (Playable* p = switcher_->CurrentPlayable()) {
        const char* keys[3] = {"Z", "X", "C"};
        for (size_t i = 0; i < p->Abilities().size() && i < 3; ++i)
            s.abilities.push_back({keys[i], p->Abilities()[i]->Name(), p->Abilities()[i]->CooldownFraction()});
    }
    if (!npc || !s.canTalk) {
        if (Interactable* it = sandbox_->Target(w)) s.prompt = it->Prompt(w);
    }
    if (const Prop* held = sandbox_->Held()) s.held = held->Name();
    s.fade = std::min(1.0f, w.fadeSeconds);
    s.sleep = std::min(1.0f, sleepHold_ / 1.2f);
    s.puzzlesSolved = puzzles_->SolvedCount(w);
    s.puzzlesTotal = puzzles_->Count();
    hud_->Draw(s);

    if (conversation_) {
        hud_->DrawDialogue(conversation_->Speaker().Name(), conversation_->VisibleLine(), conversation_->ChoiceTexts(),
                           conversation_->Speaker().Trust(), conversation_->Revealing());
    }
    if (overlay_ == Overlay::Drawing) hud_->DrawDrawingHint();
    if (overlay_ == Overlay::Switches) {
        const bool power[4] = {classroom_->Powered(Power::Lights), classroom_->Powered(Power::Fans),
                               classroom_->Powered(Power::Projector), classroom_->Powered(Power::AC)};
        hud_->DrawSwitchMenu(power);
    }
    if (overlay_ == Overlay::Journal) hud_->DrawJournal(*journal_, journalScroll_);
    if (overlay_ == Overlay::Note) hud_->DrawNoteInput(note_);
    EndDrawing();
}
