#pragma once
// The 10-minute lecture that repeats every loop: who says what, and when.
#include <string>
#include <vector>

struct ScriptLine {
    float minute;          // minutes after 11:00
    float seconds;         // how long the subtitle stays up
    std::string speaker;   // NPC name
    std::string text;
};

class LectureScript {
public:
    LectureScript();

    // The line being spoken at this moment, or nullptr.
    const ScriptLine* LineAt(float minute) const;
    const std::vector<ScriptLine>& Lines() const { return lines_; }

private:
    std::vector<ScriptLine> lines_;
};
