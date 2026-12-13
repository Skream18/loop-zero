#pragma once
// Owns the window and every system, and runs the main loop.
// Game is also a LoopListener: it puts the player back at 11:00.
#include "loop/LoopListener.h"

#include <memory>
#include <string>

class MeshLibrary;
class LightingSystem;
class TextureBank;
class Renderer;
class Classroom;
class Cast;
class Player;
class LoopManager;
class LectureScript;
class Journal;
class Hud;
class Conversation;
class Sandbox;
class Reactions;
class CharacterSwitcher;
class PuzzleManager;
class World;

struct TestOptions {
    int shotPreset = -1;      // >= 0: screenshot mode
    float startMinute = 0.0f;
    float shotDelay = 2.5f;
    bool autoTalk = false;
    int possess = -1;         // switch into this student at the start
    float chaos = 0.0f;
    std::string power;        // e.g. "fp" = fans and projector off
};

class Game : public LoopListener {
public:
    explicit Game(const TestOptions& options);
    ~Game() override;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void Run();

    // LoopListener
    void OnLoopReset(int newLoop) override;

private:
    enum class Overlay { None, Journal, Note, Drawing, Switches };

    void Update(float dt);
    void HandleInput(float dt);
    void UpdateOverlay();
    void UpdateDrawing();
    void UpdateSwitchMenu();
    void UpdateLecture();
    void UpdateConversation(float dt);
    void EndConversation();
    void Wrestle();
    void FallAsleep();
    void Draw() const;
    void ApplyCameraPreset(int index);
    void SetCursorFree(bool free) const;

    TestOptions test_;
    int frame_ = 0;
    float runTime_ = 0.0f;
    bool quit_ = false;
    Overlay overlay_ = Overlay::None;
    std::string note_;
    int journalScroll_ = 0;
    int lastLineIndex_ = -1;
    float sleepHold_ = 0.0f;
    bool oldInkRemarked_ = false;
    bool drewThisVisit_ = false;
    bool notesDropped_[3] = {false, false, false};

    std::unique_ptr<MeshLibrary> meshes_;
    std::unique_ptr<LightingSystem> lighting_;
    std::unique_ptr<TextureBank> textures_;
    std::unique_ptr<Renderer> renderer_;
    std::unique_ptr<Classroom> classroom_;
    std::unique_ptr<Cast> cast_;
    std::unique_ptr<Player> player_;
    std::unique_ptr<Journal> journal_;
    std::unique_ptr<LectureScript> script_;
    std::unique_ptr<LoopManager> loop_;
    std::unique_ptr<Hud> hud_;
    std::unique_ptr<Conversation> conversation_;
    std::unique_ptr<Sandbox> sandbox_;
    std::unique_ptr<Reactions> reactions_;
    std::unique_ptr<CharacterSwitcher> switcher_;
    std::unique_ptr<PuzzleManager> puzzles_;
    std::unique_ptr<World> world_;
};
