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

class Game : public LoopListener {
public:
    // shotPreset >= 0: jump to a camera preset, save a screenshot, quit.
    // startMinute: begin the loop this many minutes after 11:00 (testing).
    explicit Game(int shotPreset = -1, float startMinute = 0.0f, float shotDelay = 2.5f, bool autoTalk = false);
    ~Game() override;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void Run();

    // LoopListener
    void OnLoopReset(int newLoop) override;

private:
    enum class Overlay { None, Journal, Note };

    void Update(float dt);
    void UpdateOverlay();
    void UpdateLecture();
    void UpdateConversation(float dt);
    void EndConversation();
    void Draw() const;
    void ApplyCameraPreset(int index);

    int shotPreset_;
    int frame_ = 0;
    float shotDelay_;
    bool autoTalk_;
    float runTime_ = 0.0f;
    bool quit_ = false;
    Overlay overlay_ = Overlay::None;
    std::string note_;
    int journalScroll_ = 0;
    int lastLineIndex_ = -1;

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
};
