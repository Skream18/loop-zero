#include "core/Game.h"

#include "actors/Cast.h"
#include "core/LightingSystem.h"
#include "core/MeshLibrary.h"
#include "dialogue/Conversation.h"
#include "core/Renderer.h"
#include "core/TextureBank.h"
#include "entities/Player.h"
#include "loop/Journal.h"
#include "loop/LectureScript.h"
#include "loop/LoopManager.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "ui/Hud.h"
#include "world/Classroom.h"

#include <algorithm>

namespace {
// Camera views: 0-2 match the reference photos, 3-6 frame each character,
// 7 is your own spot at the start of every loop.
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
};
constexpr int kStartPreset = 7;
constexpr float kRealSecondsPerGameMinute = 60.0f;   // the loop lasts 10 real minutes
constexpr float kFastForward = 12.0f;                // holding F
constexpr float kTalkDistance = 2.6f;
} // namespace

Game::Game(int shotPreset, float startMinute, float shotDelay, bool autoTalk)
    : shotPreset_(shotPreset), shotDelay_(shotDelay), autoTalk_(autoTalk)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1600, 900, "PERIOD ZERO");
    SetExitKey(KEY_NULL);   // Esc is handled by us (it also closes the journal)
    SetTargetFPS(144);

    meshes_    = std::make_unique<MeshLibrary>();
    lighting_  = std::make_unique<LightingSystem>();
    textures_  = std::make_unique<TextureBank>();
    renderer_  = std::make_unique<Renderer>(*meshes_, *lighting_);
    classroom_ = std::make_unique<Classroom>(*textures_);
    cast_      = std::make_unique<Cast>(*textures_);
    player_    = std::make_unique<Player>(Vector3{0, 0, 0}, 0.0f);
    hud_       = std::make_unique<Hud>();
    script_    = std::make_unique<LectureScript>();

    // Screenshot runs must never touch the real save file.
    journal_ = std::make_unique<Journal>(shotPreset_ >= 0 ? std::string() : std::string("period_zero.sav"));
    journal_->Load();

    loop_ = std::make_unique<LoopManager>(kRealSecondsPerGameMinute, journal_->LoopsSurvived() + 1);
    loop_->AddListener(journal_.get());
    loop_->AddListener(cast_.get());
    loop_->AddListener(this);
    loop_->StartAt(startMinute);

    const BoundingBox bounds = classroom_->Bounds();
    lighting_->SetRoomBounds(bounds.min, bounds.max);

    ApplyCameraPreset(shotPreset_ >= 0 ? shotPreset_ : kStartPreset);
    if (shotPreset_ < 0) DisableCursor();
    if (journal_->LoopsSurvived() > 0) hud_->Toast("...11:00 again. You remember everything.");
}

Game::~Game()
{
    // Free GPU resources before the window (and its OpenGL context) goes away.
    conversation_.reset();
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

void Game::OnLoopReset(int newLoop)
{
    if (shotPreset_ < 0) ApplyCameraPreset(kStartPreset);
    lastLineIndex_ = -1;
    hud_->Toast(newLoop == 2 ? "11:00. Wait... didn't this already happen?" : "11:00. Again.");
}

void Game::Run()
{
    while (!WindowShouldClose() && !quit_) {
        if (shotPreset_ >= 0 && runTime_ >= shotDelay_ && frame_ > 30) {
            TakeScreenshot(TextFormat("shot_%d.png", shotPreset_));
            break;
        }
        const float dt = std::min(GetFrameTime(), 0.05f);
        runTime_ += dt;
        Update(dt);
        Draw();
        ++frame_;
    }
}

// Journal and note-writing screens pause the world.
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
    // Note input.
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

// Who is talking right now, and automatic journal notes about it.
void Game::UpdateLecture()
{
    const ScriptLine* line = loop_->WorldRuns() ? script_->LineAt(loop_->Clock().Elapsed()) : nullptr;
    cast_->SetSpeaker(line ? line->speaker : std::string());
    if (!line) return;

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

void Game::EndConversation()
{
    conversation_.reset();
    if (shotPreset_ < 0) DisableCursor();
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

void Game::Update(float dt)
{
    hud_->Update(dt);

    if (overlay_ != Overlay::None) {
        UpdateOverlay();
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE) && !conversation_) quit_ = true;
    const bool talkPressed = IsKeyPressed(KEY_E) || (autoTalk_ && frame_ == 20);
    if (!conversation_ && talkPressed && loop_->GetPhase() == LoopManager::Phase::Running) {
        if (NPC* npc = cast_->TalkTarget(player_->GetCamera(), kTalkDistance)) {
            conversation_ = std::make_unique<Conversation>(*npc, *journal_, loop_->Loop(), loop_->Clock().Elapsed());
            EnableCursor();
            if (conversation_->Finished()) EndConversation();
        }
    }
    if (IsKeyPressed(KEY_TAB)) {
        if (IsCursorHidden()) EnableCursor(); else DisableCursor();
    }
    if (journal_->Unlocked() && IsKeyPressed(KEY_J)) {
        overlay_ = Overlay::Journal;
        journalScroll_ = 0;
        journal_->MarkRead();
        return;
    }
    if (journal_->Unlocked() && IsKeyPressed(KEY_N)) {
        overlay_ = Overlay::Note;
        note_.clear();
        while (GetCharPressed() > 0) {}   // don't type the 'n' itself
        return;
    }
    if (IsKeyPressed(KEY_F9)) {           // forget everything
        journal_->Wipe();
        hud_->Toast("Memory wiped. Restart the game for a fresh first loop.");
    }
    if (IsKeyPressed(KEY_P)) TakeScreenshot("period_zero.png");

    const bool fast = IsKeyDown(KEY_F) && shotPreset_ < 0;
    loop_->Update(dt, fast ? kFastForward : 1.0f);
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
    }
    classroom_->SetClockTime(loop_->Clock().MinutesSinceMidnight());
    classroom_->SetDoorOpen(cast_->DoorOpen());

    if (shotPreset_ < 0 && !conversation_ && loop_->GetPhase() == LoopManager::Phase::Running) {
        std::vector<BoundingBox> colliders = classroom_->Colliders();
        cast_->CollectColliders(colliders);
        player_->Update(dt, colliders, classroom_->Bounds());
    }

    lighting_->SetLights(classroom_->Lights());
    lighting_->SetViewPosition(player_->GetEye());
    lighting_->SetFreeze(loop_->FreezeAmount());
}

void Game::Draw() const
{
    BeginDrawing();
    ClearBackground({20, 19, 18, 255});

    BeginMode3D(player_->GetCamera());
    rlDisableBackfaceCulling();       // the shader lights both sides of thin panels
    classroom_->Draw(*renderer_);
    cast_->Draw(*renderer_);
    rlDisableDepthMask();             // soft shadows blend over the floor
    classroom_->DrawTransparent(*renderer_);
    cast_->DrawTransparent(*renderer_);
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
    EndMode3D();

    HudState s;
    s.clockText = loop_->Clock().Text();
    s.loop = loop_->Loop();
    s.minute = loop_->Clock().Elapsed();
    s.line = loop_->WorldRuns() ? script_->LineAt(s.minute) : nullptr;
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
    hud_->Draw(s);
    if (conversation_) {
        hud_->DrawDialogue(conversation_->Speaker().Name(), conversation_->VisibleLine(), conversation_->ChoiceTexts(),
                           conversation_->Speaker().Trust(), conversation_->Revealing());
    }
    if (overlay_ == Overlay::Journal) hud_->DrawJournal(*journal_, journalScroll_);
    if (overlay_ == Overlay::Note) hud_->DrawNoteInput(note_);
    EndDrawing();
}
