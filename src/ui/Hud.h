#pragma once
// Everything drawn on top of the 3D view: clock, subtitles, name tags,
// the journal, the note input and the freeze / flash effects.
#include "loop/Journal.h"
#include "loop/LectureScript.h"
#include "raylib.h"

#include <string>
#include <vector>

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
    void DrawDialogue(const std::string& speaker, const std::string& line, const std::vector<std::string>& choices,
                      int trust, bool revealing) const;
    void Toast(const std::string& text, float seconds = 3.5f);
    void Update(float dt);

private:
    void Text(const char* text, float x, float y, float size, Color color) const;
    float Measure(const char* text, float size) const;
    void DrawSubtitle(const ScriptLine& line) const;
    void DrawEffects(const HudState& s) const;

    Font font_{};
    Font hand_{};
    bool ownsFont_ = false, ownsHand_ = false;
    std::string toast_;
    float toastTime_ = 0.0f;
};
