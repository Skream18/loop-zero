#pragma once
// Owns the window and every system, and runs the main loop.
// Game is also a LoopListener: it puts the player back at 11:00.
#include "loop/LoopListener.h"

#include "raylib.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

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
class PowerSet;
class GlitchDirector;
class GameMode;
class AudioManager;
class Area;
class AreaKit;
class AreaTextures;
class Crowd;
class NPC;
class Roam;
class SettingsScreen;
struct Settings;
class InputMap;

struct TestOptions {
    int shotPreset = -1;      // >= 0: screenshot mode
    float startMinute = 0.0f;
    float shotDelay = 2.5f;
    bool autoTalk = false;
    int possess = -1;         // switch into this student at the start
    float chaos = 0.0f;
    std::string power;        // e.g. "fp" = fans and projector off
    int mode = 0;             // index into AllModes()
    std::string flags;        // comma-separated loop flags/knowledge to pre-set (testing)
    int loop = 1;             // start at this loop number (testing)
    int area = 0;             // 0 = classroom, 1-5 = campus areas (testing)
    bool hasSpot = false;     // --spot x z yaw: stand here at the start (testing)
    float hour = -1.0f;       // --hour: campus time of day
    std::string roam;         // --roam: hold, throw, aim, map, stats (testing)
    int game = -1;            // --game: 10 * game + option (0x cricket, 1x football, 2x penalties, 3x volleyball)
    int testPart = 0;         // 0 = everything
    bool autoTest = false;    // --autotest: presses the outdoor controls and prints PASS/FAIL
    float spotX = 0, spotZ = 0, spotYaw = 0;
};

class Game : public LoopListener {
public:
    explicit Game(const TestOptions& options);
    ~Game() override;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void Run();
    int ExitCode() const { return exitCode_; }
    bool BackToMenu() const { return backToMenu_; }

    // LoopListener
    void OnLoopReset(int newLoop) override;

private:
    enum class Overlay { None, Journal, Note, Drawing, Switches, Pause, Settings };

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
    void DrawClassroom() const;
    void DrawClassroomHud() const;
    void DrawOverlays() const;
    void UpdateSound(float dt);
    void UpdateRoam(float dt);
    void ApplySettings();
    int RunAutoTest();       // all parts, or the one chosen with --autotest N
    int TestWalking();       // 1: settings, time, moving, throwing
    int TestVehicles();      // 2
    int TestPeople();        // 3
    int TestInterior();      // 4
    int TestSports();        // 5
    void Travel(const struct ActionResult& to);   // through a door into another area
    void EnterArea(int index);   // -1 = back to the classroom
    void StartConversation(NPC& npc);
    void ApplyCameraPreset(int index);
    void SetCursorFree(bool free) const;
    void StartEnding(const std::string& title, const std::string& text, bool story);
    void UpdateEnding(float dt);
    void Accuse();
    void DrawXray() const;
    std::vector<std::pair<Vector3, std::string>> XrayItems() const;

    TestOptions test_;
    int frame_ = 0;
    float runTime_ = 0.0f;
    bool quit_ = false;
    int exitCode_ = 0;
    std::string settingsPath_;
    Overlay overlay_ = Overlay::None;
    std::string note_;
    int journalScroll_ = 0;
    int lastLineIndex_ = -1;
    float sleepHold_ = 0.0f;
    bool oldInkRemarked_ = false;
    bool drewThisVisit_ = false;
    bool notesDropped_[3] = {false, false, false};
    bool backToMenu_ = false;
    float stepTimer_ = 0.0f;
    float squeakTimer_ = 0.0f;
    float lastDoor_ = 0.0f;
    std::map<const void*, float> npcSteps_;
    bool ending_ = false;
    bool endingStory_ = false;
    float endingTime_ = 0.0f;
    std::string endingTitle_, endingText_;
    const struct ScriptLine* shownLine_ = nullptr;

    std::unique_ptr<struct Settings> settings_;
    std::unique_ptr<InputMap> input_;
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
    std::unique_ptr<PowerSet> powers_;
    std::unique_ptr<GlitchDirector> glitch_;
    std::unique_ptr<GameMode> mode_;
    std::unique_ptr<AudioManager> audio_;
    std::unique_ptr<AreaTextures> areaTextures_;
    std::unique_ptr<AreaKit> areaKit_;
    std::vector<std::unique_ptr<Area>> areas_;
    std::unique_ptr<Crowd> crowd_;      // the people walking around the campus areas
    std::unique_ptr<Roam> roam_;        // third-person walking around in them
    std::unique_ptr<SettingsScreen> settingsScreen_;
    int area_ = -1;                // which campus area you are in (-1 = the classroom)
};
