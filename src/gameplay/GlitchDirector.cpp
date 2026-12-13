#include "gameplay/GlitchDirector.h"

#include "actors/Cast.h"
#include "actors/Echo.h"
#include "world/Classroom.h"

#include <algorithm>

void GlitchDirector::Update(World& w, int puzzlesSolved, bool allowEcho)
{
    int secrets = 0;
    for (const char* k : {"secret-abdur-rehman", "secret-fahad-ahmed", "secret-sami-munir", "secret-the-professor"})
        secrets += w.Knows(k) ? 1 : 0;
    // Nothing breaks in the first two loops; then it gets worse with every loop and every discovery.
    level_ = std::clamp((w.Loop() - 2) * 0.12f + secrets * 0.12f + puzzlesSolved * 0.05f, 0.0f, 1.0f);
    if (w.Loop() <= 2) level_ = 0.0f;

    const bool desks = level_ >= 0.25f;
    w.classroom.SetGhostDesks(desks);
    if (desks)
        w.Learn("glitch-desks", "There are desks in the room that weren't there before. They flicker. The classroom is "
                                "starting to duplicate itself.");

    if (allowEcho) {
        const bool echo = level_ >= 0.45f;
        w.cast.GetEcho().SetHidden(!echo);
        if (echo)
            w.Learn("glitch-echo", "Someone is sitting in the back row who wasn't there before. He looks exactly like "
                                   "me. He never stops watching.");
    }
}

const ScriptLine* GlitchDirector::Filter(const ScriptLine* line, int index, int loop)
{
    if (!line || level_ < 0.35f || line->speaker != "The Professor") return line;
    // Every third line (shifting each loop) is skipped or stutters.
    if ((index + loop) % 3 != 0) return line;
    glitched_ = *line;
    const std::string start = line->text.substr(0, std::min<size_t>(18, line->text.size()));
    glitched_.text = level_ > 0.7f ? "...  ...  ...  (he skips the line entirely, staring at the clock)"
                                   : start + "- " + start + "- " + start + "...";
    return &glitched_;
}
