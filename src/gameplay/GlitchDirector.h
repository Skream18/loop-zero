#pragma once
// The classroom starts breaking the longer the loop goes on and the more
// you uncover: desks duplicate, the professor skips lines, and a second
// "you" appears in the back row. The director decides how broken it is.
#include "gameplay/World.h"
#include "loop/LectureScript.h"

class GlitchDirector {
public:
    void Update(World& world, int puzzlesSolved, bool allowEcho);
    float Level() const { return level_; }

    // The professor's line, possibly mangled by the glitch.
    const ScriptLine* Filter(const ScriptLine* line, int index, int loop);

private:
    float level_ = 0.0f;
    ScriptLine glitched_{};
};
