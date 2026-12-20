#pragma once
// Everything drawn on top of the 3D view: clock, subtitles, name tags,
// the journal, the note input and the freeze / flash effects.
#include "loop/Journal.h"
#include "loop/LectureScript.h"
#include "raylib.h"

#include <string>
#include <vector>

struct AbilityView {
    std::string key;
    std::string name;
    float cooldown = 0.0f;   // 0 ready .. 1 just used
};

struct PowerView {
    std::string key;
    std::string name;
    int usesLeft = 0;
    bool unlocked = false;
};

struct XrayLabel {
    Vector2 screen;
    std::string text;
};

struct HudState {
    std::string clockText;
    int loop = 1;
    float minute = 0.0f;              // minutes since 11:00
    const ScriptLine* line = nullptr;
    const char* lookName = nullptr;
    const char* lookRole = nullptr;
    bool canTalk = false;            // shows "E  Talk" under the name tag
    bool inConversation = false;
    float freeze = 0.0f;
    float flash = 0.0f;
    bool fastForward = false;
    bool journalUnlocked = false;
    bool journalUnread = false;
    // Milestone 3b / 4
    float chaos = 0.0f;
    bool glitch = false;
    std::string character = "You";
    std::vector<AbilityView> abilities;
    std::string useKey = "E", timeKey = "F";   // labels of the rebindable keys
    std::string prompt;               // "E  ..." for the thing you look at
    std::string held;                 // what is in your hand
    float fade = 0.0f;                // black fade 0..1
    float sleep = 0.0f;               // holding G 0..1
    int puzzlesSolved = 0, puzzlesTotal = 0;
    // Milestones 5-7
    std::string mode;
    std::string objective;
    std::vector<PowerView> powers;
    std::vector<XrayLabel> xray;
    bool accuse = false;             // show "K accuse"
};

class Hud {
public:
    Hud();
    ~Hud();
    Hud(const Hud&) = delete;
    Hud& operator=(const Hud&) = delete;

    void Draw(const HudState& s) const;
    void DrawJournal(const Journal& journal, int scroll) const;
    void DrawNoteInput(const std::string& text) const;
    void DrawSwitchMenu(const bool power[4]) const;
    void DrawDrawingHint() const;
    void DrawEnding(const std::string& title, const std::string& text, float time, bool canContinue,
                    const std::string& continueText) const;
    void DrawQuiz(const std::string& question, const std::string answers[3]) const;
    void DrawPause(int hovered) const;
    // Which pause button (0 Resume, 1 Settings, 2 Main menu, 3 Exit game) is at this screen point, or -1.
    int PauseHit(Vector2 point) const;
    void DrawDialogue(const std::string& speaker, const std::string& line, const std::vector<std::string>& choices,
                      int trust, bool revealing) const;
    void Toast(const std::string& text, float seconds = 3.5f);
    void Update(float dt);

    // Building blocks shared with the roaming HUD and the settings page.
    void Text(const char* text, float x, float y, float size, Color color) const;    // with a drop shadow
    void Plain(const char* text, float x, float y, float size, Color color) const;
    float Measure(const char* text, float size) const;
    void DrawSubtitle(const ScriptLine& line) const;
    void DrawToast() const;
    std::vector<std::string> WrapText(const std::string& text, float maxWidth, float size) const;

private:
    void DrawEffects(const HudState& s) const;

    Font font_{};
    Font hand_{};
    bool ownsFont_ = false, ownsHand_ = false;
    std::string toast_;
    float toastTime_ = 0.0f;
};
