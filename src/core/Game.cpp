#include "core/Game.h"

#include "actors/Cast.h"
#include "actors/Professor.h"
#include "core/LightingSystem.h"
#include "core/MeshLibrary.h"
#include "core/Renderer.h"
#include "core/Settings.h"
#include "core/TextureBank.h"
#include "dialogue/Conversation.h"
#include "entities/Player.h"
#include "gameplay/Ability.h"
#include "actors/Echo.h"
#include "areas/Area.h"
#include "areas/BlockInterior.h"
#include "areas/Crowd.h"
#include "audio/AudioManager.h"
#include "gameplay/CharacterSwitcher.h"
#include "gameplay/GlitchDirector.h"
#include "gameplay/Powers.h"
#include "modes/GameMode.h"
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
#include "roam/Roam.h"
#include "ui/Hud.h"
#include "ui/SettingsScreen.h"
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
    {{1.0f, 1.6f, -2.2f}, {3.6f, 0.4f, -2.9f}},     // 10: front walkway (ghost desks)
    {{0.5f, 1.5f, 1.6f}, {0.56f, 1.0f, 3.97f}},     // 11: back row (the echo)
};
constexpr int kStartPreset = 7;
constexpr float kRealSecondsPerGameMinute = 60.0f;   // the loop lasts 10 real minutes
constexpr float kFastForward = 12.0f;                // holding F
constexpr float kTalkDistance = 2.0f;   // you have to walk up to people
constexpr float kNameTagDistance = 3.0f;
const char* kStudentNames[3] = {"Abdur Rehman", "Fahad Ahmed", "Sami Munir"};
} // namespace

Game::Game(const TestOptions& options) : test_(options)
{
    // (The window is created once in main, so you can return to the menu.)
    settings_  = std::make_unique<Settings>();
    input_     = std::make_unique<InputMap>(*settings_);
    // Test runs use the default settings and never save any.
    if (test_.shotPreset < 0 && !test_.autoTest) settingsPath_ = "period_zero_settings.txt";
    settings_->Load(settingsPath_);
    mode_      = MakeMode(test_.mode);
    meshes_    = std::make_unique<MeshLibrary>();
    lighting_  = std::make_unique<LightingSystem>();
    textures_  = std::make_unique<TextureBank>();
    // Labels are drawn into textures; make them now, not in the middle of a frame.
    for (const char* t : {"07", "BREAK IT", "IT WATCHES FROM THE WALL", "~Lecture() { release(everything); }"})
        textures_->Label(t);
    renderer_  = std::make_unique<Renderer>(*meshes_, *lighting_);
    classroom_ = std::make_unique<Classroom>(*textures_);
    cast_      = std::make_unique<Cast>(*textures_);
    if (mode_->Horror()) {
        cast_->SetHorror(true);
        cast_->Rebuild();
    }
    powers_    = std::make_unique<PowerSet>();
    glitch_    = std::make_unique<GlitchDirector>();
    player_    = std::make_unique<Player>(Vector3{0, 0, 0}, 0.0f);
    player_->SetControls(input_.get(), settings_.get());
    hud_       = std::make_unique<Hud>();
    settingsScreen_ = std::make_unique<SettingsScreen>(*settings_, *hud_);
    script_    = std::make_unique<LectureScript>();
    sandbox_   = std::make_unique<Sandbox>(*textures_);
    reactions_ = std::make_unique<Reactions>();
    switcher_  = std::make_unique<CharacterSwitcher>();
    puzzles_   = std::make_unique<PuzzleManager>();

    // The campus areas around the classroom (built from the reference photos).
    areaTextures_ = std::make_unique<AreaTextures>();
    areaKit_      = std::make_unique<AreaKit>(*renderer_, *areaTextures_, *textures_);
    crowd_        = std::make_unique<Crowd>(*textures_);
    areas_.push_back(std::make_unique<CricketGround>(*areaTextures_));
    areas_.push_back(std::make_unique<SportsComplex>(*areaTextures_));
    areas_.push_back(std::make_unique<Basement>(*areaTextures_));
    areas_.push_back(std::make_unique<AcademicBlock>(*areaTextures_));
    areas_.push_back(std::make_unique<BusStand>(*areaTextures_));
    areas_.push_back(std::make_unique<BlockInterior>(*areaTextures_));

    // Screenshot runs must never touch the real save file.
    journal_ = std::make_unique<Journal>(test_.shotPreset >= 0 || test_.autoTest ? std::string() : mode_->SaveFile());
    journal_->Load();

    loop_ = std::make_unique<LoopManager>(kRealSecondsPerGameMinute, std::max(test_.loop, journal_->LoopsSurvived() + 1));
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
    world_->mode = mode_.get();
    audio_ = std::make_unique<AudioManager>();
    world_->audio = audio_.get();
    roam_ = std::make_unique<Roam>(Roam::Context{*renderer_, *lighting_, *meshes_, *textures_, *areaKit_, *audio_, *hud_,
                                                 *reactions_, *crowd_, *settings_, *input_});
    ApplySettings();
    world_->AddListener(audio_.get());
    loop_->AddListener(audio_.get());
    // Testing: pre-set knowledge ("key") or loop flags ("!flag").
    {
        std::string f = test_.flags + ",";
        for (size_t a = 0, b; (b = f.find(',', a)) != std::string::npos; a = b + 1) {
            const std::string k = f.substr(a, b - a);
            if (k.empty()) continue;
            if (k == "pause") overlay_ = Overlay::Pause;
            else if (k == "settings") { overlay_ = Overlay::Settings; settingsScreen_->Open(); }
            else if (k == "xray") world_->xraySeconds = 999.0f;
            else if (k[0] == '!') journal_->SetLoopFlag(k.substr(1));
            else journal_->AddOnce(k, 1, "11:00", "(test) " + k);
        }
    }
    mode_->OnStart(*world_);

    const BoundingBox bounds = classroom_->Bounds();
    lighting_->SetRoomBounds(bounds.min, bounds.max);

    ApplyCameraPreset(test_.shotPreset >= 0 ? test_.shotPreset : kStartPreset);
    if (test_.possess >= 0) switcher_->SwitchTo(test_.possess, *world_);
    if (test_.area > 0) EnterArea(test_.area - 1);
    if (test_.hour >= 0.0f) roam_->SetHour(test_.hour);
    if (test_.hasSpot) {
        if (area_ >= 0) roam_->Place({test_.spotX, 0, test_.spotZ}, test_.spotYaw);
        else player_->Teleport({test_.spotX, 0, test_.spotZ}, test_.spotYaw);
    }
    if (area_ >= 0) {
        if (test_.roam.find("drive") != std::string::npos || test_.roam.find("cockpit") != std::string::npos) {
            Vehicle* nearest = nullptr;
            for (auto& v : roam_->Vehicles())
                if (!nearest || v->DistanceTo(roam_->Body().Feet()) < nearest->DistanceTo(roam_->Body().Feet())) nearest = v.get();
            if (nearest) roam_->EnterVehicle(*nearest);
            roam_->SetCockpit(test_.roam.find("cockpit") != std::string::npos);
        }
        if (test_.game >= 0) {
            roam_->StartSport(test_.game / 10, test_.game % 10);
            roam_->Playing()->SetAuto(test_.roam.find("auto") != std::string::npos);
        }
        auto asked = [this](const char* what) { return test_.roam.find(what) != std::string::npos; };
        if (asked("hold") || asked("throw") || asked("aim")) roam_->GiveStone();
        if (asked("map")) roam_->ShowBigMap(true);
        if (asked("stats")) roam_->ShowStats(true);
    }
    for (char c : test_.power) {
        if (c == 'f') classroom_->SetPower(Power::Fans, false);
        if (c == 'p') classroom_->SetPower(Power::Projector, false);
        if (c == 'l') classroom_->SetPower(Power::Lights, false);
        if (c == 'a') classroom_->SetPower(Power::AC, false);
    }
    if (test_.shotPreset < 0) DisableCursor();
    if (journal_->LoopsSurvived() > 0) hud_->Toast("...11:00 again. You remember everything.");
    if (mode_->Horror()) lighting_->SetMood(mode_->LightLevel());
}

Game::~Game()
{
    // Free GPU resources before the window (and its OpenGL context) goes away.
    conversation_.reset();   // before the people it points at
    world_.reset();
    settingsScreen_.reset();
    roam_.reset();
    areas_.clear();
    crowd_.reset();
    areaKit_.reset();
    areaTextures_.reset();
    audio_.reset();
    sandbox_.reset();
    hud_.reset();
    player_.reset();
    cast_.reset();
    classroom_.reset();
    renderer_.reset();
    textures_.reset();
    lighting_.reset();
    meshes_.reset();
    lighting_.reset();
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
    if (area_ >= 0) EnterArea(-1);   // every loop starts back in the classroom
    if (roam_) roam_->ResetWorld();  // broken windows, doors and boards are as they were
    for (auto& a : areas_) a->Reset();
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
    world_->xraySeconds = 0.0f;
    world_->chaos.Set(0.0f);
    powers_->NewLoop();
    mode_->OnLoopReset(*world_, newLoop);
    hud_->Toast(newLoop == 2 ? "11:00. Wait... didn't this already happen?" : "11:00. Again.");
}

void Game::Run()
{
    if (test_.autoTest) {
        exitCode_ = RunAutoTest();
        return;
    }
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
        squeakTimer_ -= GetFrameTime();
        if (squeakTimer_ <= 0.0f) {   // marker squeaks as you write
            squeakTimer_ = 0.16f;
            audio_->Play(Sfx::Squeak, {3.75f, 1.55f, -4.7f}, 0.7f, 0.9f + 0.2f * std::sin(static_cast<float>(GetTime()) * 7.0f));
        }
        board.AddPoint(uv);
        drewThisVisit_ = true;
    }
    if (input_->Pressed(Action::Interact) || IsKeyPressed(KEY_ESCAPE)) {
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
            audio_->PlayUi(Sfx::SwitchClick, 0.9f);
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
        if (IsKeyPressed(keys[i])) {
            conversation_->Choose(i);
            audio_->PlayUi(Sfx::UiClick, 0.35f, 1.4f);
        }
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
    const int lineIndex = line ? static_cast<int>(line - script_->Lines().data()) : -1;
    shownLine_ = glitch_->Filter(line, lineIndex, loop_->Loop());
    if (mode_->Horror() && shownLine_ && shownLine_->speaker == "The Professor") shownLine_ = nullptr;   // silent
    if (bark) shownLine_ = bark;
    const ScriptLine* speaking = bark ? bark : line;
    cast_->SetSpeaker(runs && speaking && !mode_->Horror() ? speaking->speaker : std::string());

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
    powers_->HearLecture(line->text, *world_);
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
    if (auto* sandboxMode = dynamic_cast<SandboxMode*>(mode_.get())) sandboxMode->CountWrestle();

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
    if (overlay_ == Overlay::Pause) {
        const int hit = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? hud_->PauseHit(GetMousePosition()) : -1;
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ONE) || hit == 0) { overlay_ = Overlay::None; SetCursorFree(false); }
        if (IsKeyPressed(KEY_TWO) || hit == 1) { settingsScreen_->Open(); overlay_ = Overlay::Settings; }
        if (IsKeyPressed(KEY_THREE) || hit == 2) { backToMenu_ = true; quit_ = true; }   // back to the main menu
        if (IsKeyPressed(KEY_FOUR) || hit == 3) { backToMenu_ = false; quit_ = true; }   // close the whole program
        return;
    }
    if (overlay_ == Overlay::Settings) {
        if (settingsScreen_->Update()) {
            settings_->Save(settingsPath_);
            overlay_ = Overlay::Pause;
        }
        ApplySettings();
        return;
    }
    if (conversation_) return;   // handled in UpdateConversation

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (area_ >= 0 && roam_->CloseMap()) return;
        overlay_ = Overlay::Pause;
        SetCursorFree(true);
        return;
    }
    if (IsKeyPressed(KEY_TAB)) SetCursorFree(IsCursorHidden());
    if (journal_->Unlocked() && IsKeyPressed(KEY_J)) {
        audio_->PlayUi(Sfx::Paper, 0.7f);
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
    // Preview the campus areas: F1 classroom, F2-F7 the campus areas.
    const int areaKeys[7] = {KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7};
    for (int i = 0; i < 7; ++i)
        if (IsKeyPressed(areaKeys[i]) && i - 1 != area_) EnterArea(i - 1);
    if (area_ >= 0) return;   // outdoors the Roam mode takes over

    const bool running = loop_->GetPhase() == LoopManager::Phase::Running;
    if (!running) return;

    // Exam Rush: 1-3 answer the pop quiz instead of switching.
    if (mode_->PendingQuiz()) {
        if (IsKeyPressed(KEY_ONE)) mode_->Answer(0, w);
        if (IsKeyPressed(KEY_TWO)) mode_->Answer(1, w);
        if (IsKeyPressed(KEY_THREE)) mode_->Answer(2, w);
    } else {
        // Switch character: 1 Abdur, 2 Fahad, 3 Sami, 0 yourself.
        if (IsKeyPressed(KEY_ONE)) switcher_->SwitchTo(0, w);
        if (IsKeyPressed(KEY_TWO)) switcher_->SwitchTo(1, w);
        if (IsKeyPressed(KEY_THREE)) switcher_->SwitchTo(2, w);
    }
    // Lecture powers: 5 Encapsulation, 6 Inheritance, 7 Polymorphism, 8 Constructor.
    const int powerKeys[4] = {KEY_FIVE, KEY_SIX, KEY_SEVEN, KEY_EIGHT};
    for (int i = 0; i < 4; ++i)
        if (IsKeyPressed(powerKeys[i])) powers_->All()[static_cast<size_t>(i)]->TryUse(w);
    if (IsKeyPressed(KEY_K) && mode_->UsesAccuse()) Accuse();
    if (IsKeyPressed(KEY_ZERO) || IsKeyPressed(KEY_GRAVE)) switcher_->Release(w);

    // E: talk to someone, otherwise use what you look at.
    const bool talkPressed = input_->Pressed(Action::Interact) || (test_.autoTalk && frame_ == 20);
    if (talkPressed) {
        if (NPC* npc = cast_->TalkTarget(player_->GetCamera(), kTalkDistance)) {
            StartConversation(*npc);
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
    if (ending_) {
        UpdateEnding(dt);
        return;
    }

    if (overlay_ == Overlay::Journal || overlay_ == Overlay::Note) {
        UpdateOverlay();
        return;
    }
    HandleInput(dt);
    if (overlay_ == Overlay::Pause || overlay_ == Overlay::Settings) return;   // everything waits
    if (area_ >= 0) {   // the classroom's loop waits for you while you are out
        UpdateRoam(dt);
        return;
    }
    // Late requests from abilities used this frame.
    if (w.wantSwitchMenu) { w.wantSwitchMenu = false; overlay_ = Overlay::Switches; }

    const bool fast = input_->Down(Action::Context) && test_.shotPreset < 0 && overlay_ == Overlay::None && !conversation_;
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
        if (mode_->Horror()) cast_->UpdateHorror(worldDt, player_->GetEye(), player_->Forward());
        else cast_->Update(worldDt, player_->GetEye());
        mode_->Update(worldDt, w);
        sandbox_->Update(worldDt, w);
    }
    switcher_->Update(dt, w);
    w.xraySeconds = std::max(0.0f, w.xraySeconds - dt);
    glitch_->Update(w, puzzles_->SolvedCount(w), !mode_->Horror());

    // Endings.
    if (mode_->StoryEnding() && journal_->HasLoopFlag("destructor")) {
        StartEnding("THE DESTRUCTOR WAS CALLED",
                    "Loop " + std::to_string(loop_->Loop()) + ". The professor finished the sentence, and the marker did "
                    "not fall. Abdur studied for the exam (mostly). Fahad got his chai at 11:15, and it tasted different. "
                    "Sami's notes were complete. At 11:11 the professor walked out into the corridor, retired, and smiled. "
                    "Every object that is created must one day be destroyed. Even this lecture.",
                    true);
        return;
    }
    if (mode_->Won()) {
        StartEnding(mode_->WinTitle(), mode_->WinText(), false);
        return;
    }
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
        // Walk freely between (and through) the benches; only the walls stop you.
        player_->Update(dt, {}, classroom_->Bounds());
    }

    UpdateSound(dt);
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

    renderer_->NewFrame();
    if (area_ >= 0) {
        roam_->RenderShadows();
        roam_->DrawScene();
        roam_->DrawHud(conversation_ != nullptr);
    } else {
        DrawClassroom();
        DrawClassroomHud();
    }
    DrawOverlays();
    EndDrawing();
}

void Game::DrawClassroom() const
{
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
    DrawXray();
    EndMode3D();
}

void Game::DrawClassroomHud() const
{
    const World& w = *world_;
    HudState s;
    s.clockText = loop_->Clock().Text();
    s.loop = loop_->Loop();
    s.minute = loop_->Clock().Elapsed();
    const ScriptLine* bark = reactions_->Current();
    s.line = loop_->WorldRuns() ? shownLine_ : nullptr;
    (void)bark;
    s.freeze = loop_->FreezeAmount();
    s.flash = loop_->FlashAmount();
    s.useKey = input_->Label(Action::Interact);
    s.timeKey = input_->Label(Action::Context);
    s.fastForward = input_->Down(Action::Context) && loop_->WorldRuns();
    s.journalUnlocked = journal_->Unlocked();
    s.journalUnread = journal_->HasUnread();
    const NPC* npc = loop_->WorldRuns() ? cast_->LookedAt(player_->GetCamera(), kNameTagDistance) : nullptr;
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
    s.mode = mode_->Name();
    s.objective = mode_->Objective(w);
    s.accuse = mode_->UsesAccuse();
    {
        const char* keys[4] = {"5", "6", "7", "8"};
        for (size_t i = 0; i < powers_->All().size(); ++i) {
            const auto& p = powers_->All()[i];
            s.powers.push_back({keys[i], p->Name(), p->UsesLeft(), p->Unlocked(w)});
        }
    }
    if (w.xraySeconds > 0.0f) {
        for (const auto& item : XrayItems()) {
            const Vector2 sp = GetWorldToScreen(item.first, player_->GetCamera());
            if (Vector3DotProduct(player_->Forward(), Vector3Subtract(item.first, player_->GetEye())) > 0)
                s.xray.push_back({sp, item.second});
        }
    }
    if (!ending_ || endingTime_ < 9.0f) hud_->Draw(s);
    if (const QuizQuestion* q = mode_->PendingQuiz()) hud_->DrawQuiz(q->question, q->answers);
    if (ending_ && endingTime_ >= 9.0f)
        hud_->DrawEnding(endingTitle_, endingText_, endingTime_ - 9.0f, endingTime_ > 12.0f,
                         endingStory_ ? "Press Enter  -  a new semester begins" : "Press Enter to return to the menu");
}

void Game::DrawOverlays() const
{
    if (overlay_ == Overlay::Pause) hud_->DrawPause(hud_->PauseHit(GetMousePosition()));
    if (overlay_ == Overlay::Settings) settingsScreen_->Draw();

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
}

// ------------------------------------------------------------- milestone 5-7
void Game::Accuse()
{
    NPC* npc = cast_->TalkTarget(player_->GetCamera(), kTalkDistance);
    if (!npc || npc->Name() == "The Professor" || npc == switcher_->Current()) {
        hud_->Toast("Look at a classmate (up close) to accuse them.");
        return;
    }
    mode_->Accuse(*npc, *world_);
}

std::vector<std::pair<Vector3, std::string>> Game::XrayItems() const
{
    std::vector<std::pair<Vector3, std::string>> items;
    items.push_back({{-2.1f, 0.8f, -4.2f}, "Locked drawer: an attendance register + a note"});
    if (!classroom_->Clock().IsBroken()) items.push_back({classroom_->Clock().Centre(), "Inside the clock: a tiny brass key"});
    items.push_back({{-1.9f, 2.6f, 0.0f}, "Under the blade: \"07\""});
    const char* pockets[3] = {"Pocket: a note to himself", "Pocket: a soft canteen receipt", "Bag: a folded page"};
    for (int i = 0; i < 3; ++i) {
        const NPC* n = cast_->PlayableNpc(i);
        if (n && n->IsVisible() && !n->Possessed()) items.push_back({Vector3Subtract(n->HeadPosition(), {0, 0.55f, 0}), pockets[i]});
    }
    items.push_back({Vector3Subtract(cast_->GetProfessor().HeadPosition(), {0, 0.35f, 0}), "Breast pocket: a retirement letter, dated today"});
    return items;
}

void Game::DrawXray() const
{
    if (world_->xraySeconds <= 0.0f) return;
    // Glowing outlines seen straight through walls and wood.
    rlDisableDepthTest();
    const float pulse = 0.04f + 0.01f * std::sin(static_cast<float>(GetTime()) * 6.0f);
    for (const auto& item : XrayItems())
        renderer_->Draw(Shape::Sphere, xf::Compose(item.first, {pulse, pulse, pulse}), {200, 140, 255, 255},
                        Surface{nullptr, {1, 1}, 1.0f, 2.0f});
    rlEnableDepthTest();
    world_->Learn("xray-seen", "Encapsulation let me see inside things: the clock hides a key, the lectern drawer holds "
                               "the professor's register, and his breast pocket holds a retirement letter.");
}

void Game::StartEnding(const std::string& title, const std::string& text, bool story)
{
    ending_ = true;
    endingStory_ = story;
    endingTime_ = 0.0f;
    endingTitle_ = title;
    endingText_ = text;
    conversation_.reset();
    overlay_ = Overlay::None;
    if (story) world_->Learn("ending-story", "I called the destructor. The lecture ended. ...And then a new semester began.");
}

void Game::UpdateEnding(float dt)
{
    const float before = endingTime_;
    endingTime_ += dt;
    auto at = [&](float t) { return before < t && endingTime_ >= t; };
    if (endingStory_) {
        // The professor finally finishes the sentence.
        if (at(0.5f)) reactions_->Say("The Professor", "So. When the destructor is finally called, everything the object held is...", 4.0f, true);
        if (at(4.5f)) reactions_->Say("The Professor", "...released.", 2.5f, true);
        if (at(7.0f)) reactions_->Say("The Professor", "Thank you, class. It has been an honour. Class dismissed.", 2.5f, true);
        cast_->SetSpeaker(reactions_->Current() ? "The Professor" : "");
        cast_->Update(dt, player_->GetEye());
    }
    if (endingTime_ > 12.0f && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) {
        ending_ = false;
        if (endingStory_) {
            // "Good morning, class." A new loop begins, with a new cause.
            const int semester = 2 + (journal_->Knows("semester-2") ? 1 : 0);
            world_->Learn("semester-" + std::to_string(semester),
                          "New semester. Same room, same 11:00. \"Good morning, class.\" Something else is holding on now.");
            journal_->ClearLoopFlags();
            loop_->ForceReset();
            hud_->Toast("\"Good morning, class.\"", 5.0f);
        } else {
            backToMenu_ = true;
            quit_ = true;
        }
    }
}

// ---------------------------------------------------------------------- sound
void Game::UpdateSound(float dt)
{
    AudioManager& a = *audio_;
    a.SetListener(player_->GetEye(), player_->Forward());
    const bool runs = loop_->WorldRuns();
    a.UpdateAmbience(classroom_->FansStopped() ? 0.0f : 0.45f, classroom_->Powered(Power::AC), mode_->Horror(), !runs);
    if (!runs) return;

    // Mumbles for whoever is talking (louder for the lecture/your conversation, softer for chatter).
    const auto& voices = cast_->All();
    for (const auto& npc : voices) {
        if (!npc->IsVisible() || npc->Possessed()) continue;
        const Vector3 at = npc->HeadPosition();
        if (npc->IsSpeaking()) a.Voice(npc->Name(), at, dt, 1.0f);
        else if (npc->Chattering()) a.Voice(npc->Name(), at, dt, 0.45f);
        // Their footsteps.
        if (npc->IsWalking()) {
            float& t = npcSteps_[npc.get()];
            t -= dt;
            if (t <= 0.0f) {
                t = 0.42f;
                a.Play(Sfx::Footstep, npc->GetPosition(), 0.6f, 0.85f + 0.1f * std::sin(runTime_ * 13.0f));
            }
        }
    }
    // Your own footsteps.
    if (player_->Moving() && !conversation_ && overlay_ == Overlay::None) {
        stepTimer_ -= dt;
        if (stepTimer_ <= 0.0f) {
            const bool run = input_->Down(Action::Sprint);
            stepTimer_ = run ? 0.3f : 0.45f;
            a.PlayUi(Sfx::Footstep, run ? 0.55f : 0.4f, 0.9f + 0.2f * std::sin(runTime_ * 17.0f));
        }
    } else {
        stepTimer_ = 0.1f;
    }
    // The door creaks as it starts to open.
    const float door = cast_->DoorOpen();
    if (door > 0.05f && lastDoor_ <= 0.05f) a.Play(Sfx::DoorCreak, {6.0f, 1.0f, 3.4f}, 0.8f);
    lastDoor_ = door;
}

// ------------------------------------------------------------------- areas
void Game::EnterArea(int index)
{
    conversation_.reset();   // before the crowd (and the person you talk to) is replaced
    area_ = index;
    crowd_->Enter(index, index >= 0 ? areas_[static_cast<size_t>(index)].get() : nullptr);
    if (index < 0) {
        roam_->Leave();
        conversation_.reset();
        lighting_->SetMood(mode_->Horror() ? mode_->LightLevel() : 1.0f);
        lighting_->SetEnvironment(Environment::Classroom());
        const BoundingBox b = classroom_->Bounds();
        lighting_->SetRoomBounds(b.min, b.max);
        if (test_.shotPreset < 0) ApplyCameraPreset(kStartPreset);
        hud_->Toast("Classroom");
        return;
    }
    Area& a = *areas_[static_cast<size_t>(index)];
    if (switcher_->Current()) switcher_->Release(*world_);
    conversation_.reset();
    roam_->Enter(a, index);
    hud_->Toast(a.Name());
}

void Game::StartConversation(NPC& npc)
{
    conversation_ = std::make_unique<Conversation>(npc, *journal_, loop_->Loop(), loop_->Clock().Elapsed());
    SetCursorFree(true);
    if (conversation_->Finished()) EndConversation();
}

// Walking around campus in third person.
void Game::UpdateRoam(float dt)
{
    if (conversation_) UpdateConversation(dt);
    RoamInput in = roam_->ReadInput();
    if (test_.roam.find("throw") != std::string::npos && runTime_ < 1.6f) in.throwHeld = true;   // (testing)
    if (test_.roam.find("aim") != std::string::npos) in.throwHeld = in.aim = true;
    if (test_.autoTalk && frame_ == 20) in.interact = true;
    if (test_.roam.find("gas") != std::string::npos) in.move = {test_.roam.find("turn") != std::string::npos ? 1.0f : 0.0f, 1.0f};
    if (overlay_ != Overlay::None) in = {};
    roam_->Update(dt, in, conversation_ != nullptr);
    if (NPC* npc = roam_->TakeTalkRequest()) StartConversation(*npc);
    if (ActionResult to; roam_->TakeTravel(to)) Travel(to);
}

void Game::Travel(const ActionResult& to)
{
    EnterArea(to.arg);
    roam_->Place(to.at, to.yawDeg, true);
}

void Game::ApplySettings()
{
    SetMasterVolume(settings_->masterVolume);
    audio_->SetVolumes(settings_->sfxVolume, settings_->ambientVolume);
}
