#include "ui/Hud.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

Font LoadFontOr(const char* path, int size, bool& owned)
{
    owned = false;
    if (!FileExists(path)) return GetFontDefault();
    Font f = LoadFontEx(path, size, nullptr, 0);
    if (f.texture.id == 0) return GetFontDefault();
    SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    owned = true;
    return f;
}

Color SpeakerColor(const std::string& name)
{
    if (name == "The Professor") return {255, 214, 150, 255};
    if (name == "Abdur Rehman") return {130, 196, 240, 255};
    if (name == "Fahad Ahmed") return {200, 214, 236, 255};
    if (name == "Sami Munir") return {170, 220, 150, 255};
    return WHITE;
}

// Splits text into lines that fit a width.
std::vector<std::string> Wrap(const std::string& text, float maxWidth, const Font& font, float size)
{
    std::vector<std::string> lines;
    std::string line, word;
    auto flush = [&]() {
        std::string trial = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureTextEx(font, trial.c_str(), size, 1).x > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = trial;
        }
        word.clear();
    };
    for (char c : text) {
        if (c == ' ') flush();
        else word += c;
    }
    if (!word.empty()) flush();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

} // namespace

Hud::Hud()
{
    font_ = LoadFontOr("C:/Windows/Fonts/segoeui.ttf", 40, ownsFont_);
    hand_ = LoadFontOr("C:/Windows/Fonts/segoepr.ttf", 34, ownsHand_);
}

Hud::~Hud()
{
    if (ownsFont_) UnloadFont(font_);
    if (ownsHand_) UnloadFont(hand_);
}

void Hud::Text(const char* text, float x, float y, float size, Color color) const
{
    DrawTextEx(font_, text, {x + 1, y + 1}, size, 1, {0, 0, 0, static_cast<unsigned char>(color.a * 0.7f)});
    DrawTextEx(font_, text, {x, y}, size, 1, color);
}

float Hud::Measure(const char* text, float size) const
{
    return MeasureTextEx(font_, text, size, 1).x;
}

void Hud::Toast(const std::string& text, float seconds)
{
    toast_ = text;
    toastTime_ = seconds;
}

void Hud::Update(float dt)
{
    toastTime_ = std::max(0.0f, toastTime_ - dt);
}

void Hud::Draw(const HudState& s) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());

    DrawEffects(s);
    if (s.flash > 0.6f) return;   // nothing readable through the white-out

    // Crosshair.
    DrawCircle(static_cast<int>(w / 2), static_cast<int>(h / 2), 2.5f, {255, 255, 255, 170});

    // Clock + loop counter, top-left.
    DrawRectangleRounded({14, 14, 300, 66}, 0.25f, 6, {0, 0, 0, 130});
    Text((s.clockText + " AM").c_str(), 28, 18, 34, {255, 240, 210, 255});
    const char* loopText = s.loop == 1 ? "Object-Oriented Programming" : TextFormat("Loop %d", s.loop);
    Text(loopText, 30, 54, 18, s.loop == 1 ? Color{200, 200, 200, 255} : Color{255, 150, 120, 255});
    // A thin bar showing how much of the 10 minutes is gone.
    const float progress = std::clamp(s.minute / 10.0f, 0.0f, 1.0f);
    DrawRectangle(14, 82, 300, 4, {0, 0, 0, 120});
    DrawRectangle(14, 82, static_cast<int>(300 * progress), 4,
                  progress > 0.9f ? Color{230, 90, 70, 255} : Color{240, 210, 150, 255});
    if (s.fastForward) Text(">> time passing", 30, 142, 18, {255, 220, 150, 255});

    // Chaos meter under the clock.
    DrawRectangleRounded({14, 92, 300, 22}, 0.4f, 6, {0, 0, 0, 120});
    const float c = std::clamp(s.chaos / 100.0f, 0.0f, 1.0f);
    const Color chaosCol = s.glitch ? Color{255, 60, 200, 255} : (c > 0.75f ? Color{240, 80, 60, 255} : Color{240, 170, 70, 255});
    DrawRectangleRounded({16, 94, 296 * c, 18}, 0.4f, 6, chaosCol);
    Text(s.glitch ? "CHAOS  -  THE ROOM IS GLITCHING" : "CHAOS", 24, 94, 16, {255, 255, 255, 230});
    if (s.puzzlesTotal > 0)
        Text(TextFormat("Puzzles solved: %d / %d", s.puzzlesSolved, s.puzzlesTotal), 24, 118, 17, {200, 220, 160, 255});

    // Who you are, how to switch, and your abilities (bottom-right).
    {
        const char* names[4] = {"0  You", "1  Abdur", "2  Fahad", "3  Sami"};
        const char* full[4] = {"You", "Abdur Rehman", "Fahad Ahmed", "Sami Munir"};
        float x = w - 470;
        const float y = h - 120;
        DrawRectangleRounded({x - 14, y - 10, 470, s.abilities.empty() ? 46.0f : 100.0f}, 0.15f, 6, {0, 0, 0, 130});
        for (int i = 0; i < 4; ++i) {
            const bool active = s.character == full[i];
            const float tw = Measure(names[i], 19);
            if (active) DrawRectangleRounded({x - 6, y - 4, tw + 12, 28}, 0.4f, 6, {255, 220, 150, 220});
            Text(names[i], x, y, 19, active ? Color{30, 25, 20, 255} : Color{220, 220, 220, 230});
            x += tw + 30;
        }
        float ax = w - 470;
        for (const AbilityView& a : s.abilities) {
            const std::string label = a.key + "  " + a.name;
            const float tw = Measure(label.c_str(), 18);
            const Rectangle chip{ax - 6, y + 36, tw + 12, 30};
            DrawRectangleRounded(chip, 0.4f, 6, {60, 60, 70, 220});
            if (a.cooldown > 0.0f)
                DrawRectangleRounded({chip.x, chip.y, chip.width * a.cooldown, chip.height}, 0.4f, 6, {30, 30, 34, 240});
            Text(label.c_str(), ax, y + 41, 18, a.cooldown > 0.0f ? Color{140, 140, 140, 255} : Color{255, 230, 180, 255});
            ax += tw + 22;
        }
    }

    // Mode + objective (top centre).
    if (!s.objective.empty() && toastTime_ <= 0.0f) {
        const std::string o = s.mode + ":  " + s.objective;
        const float tw = Measure(o.c_str(), 18);
        DrawRectangleRounded({w / 2 - tw / 2 - 14, 22, tw + 28, 30}, 0.4f, 6, {0, 0, 0, 120});
        Text(o.c_str(), w / 2 - tw / 2, 27, 18, {235, 225, 200, 235});
    }
    // Lecture powers (bottom-left, above the help line).
    {
        float x = 20;
        for (const PowerView& p : s.powers) {
            if (!p.unlocked) continue;
            const std::string label = p.key + "  " + p.name + " (" + std::to_string(p.usesLeft) + ")";
            const float tw = Measure(label.c_str(), 17);
            DrawRectangleRounded({x - 6, h - 72, tw + 12, 28}, 0.4f, 6, p.usesLeft > 0 ? Color{60, 40, 90, 220} : Color{40, 40, 44, 200});
            Text(label.c_str(), x, h - 68, 17, p.usesLeft > 0 ? Color{220, 190, 255, 255} : Color{130, 130, 130, 255});
            x += tw + 20;
        }
        if (s.accuse) Text("K  accuse the person you look at", x, h - 68, 17, {255, 150, 130, 255});
    }
    // X-ray labels (Encapsulation).
    for (const XrayLabel& x : s.xray) {
        const float tw = Measure(x.text.c_str(), 17);
        DrawRectangleRounded({x.screen.x - tw / 2 - 8, x.screen.y - 30, tw + 16, 24}, 0.4f, 6, {60, 20, 90, 200});
        Text(x.text.c_str(), x.screen.x - tw / 2, x.screen.y - 27, 17, {230, 200, 255, 255});
    }

    // What's in your hand, and what you can do with what you look at.
    if (!s.held.empty()) Text(("Holding: " + s.held + "   (click throw, Q drop)").c_str(), w / 2 - 170, h - 120, 18, {230, 230, 230, 220});
    if (!s.prompt.empty() && !s.lookName && !s.inConversation) {
        const std::string p = s.useKey + "   " + s.prompt;
        const float tw = Measure(p.c_str(), 20);
        DrawRectangleRounded({w / 2 - tw / 2 - 12, h / 2 + 40, tw + 24, 32}, 0.4f, 6, {255, 220, 150, 200});
        DrawTextEx(font_, p.c_str(), {w / 2 - tw / 2, h / 2 + 45}, 20, 1, {30, 25, 20, 255});
    }
    if (s.sleep > 0.0f) {
        DrawRectangleRounded({w / 2 - 100, h / 2 + 90, 200, 10}, 0.5f, 6, {0, 0, 0, 150});
        DrawRectangleRounded({w / 2 - 100, h / 2 + 90, 200 * s.sleep, 10}, 0.5f, 6, {170, 190, 255, 230});
        Text("falling asleep...", w / 2 - 60, h / 2 + 104, 17, {200, 210, 255, 230});
    }

    // Name tag of whoever you look at.
    if (s.lookName && !s.inConversation) {
        const float nw = Measure(s.lookName, 26), rw = Measure(s.lookRole, 18);
        const float bw = std::max(nw, rw) + 32;
        DrawRectangleRounded({w / 2 - bw / 2, h / 2 + 36, bw, 62}, 0.3f, 6, {0, 0, 0, 140});
        Text(s.lookName, w / 2 - nw / 2, h / 2 + 40, 26, {255, 236, 190, 255});
        Text(s.lookRole, w / 2 - rw / 2, h / 2 + 70, 18, {215, 215, 215, 255});
        if (s.canTalk) {
            const std::string talkText = s.useKey + "   Talk";
            const char* talk = talkText.c_str();
            const float tw = Measure(talk, 20);
            DrawRectangleRounded({w / 2 - tw / 2 - 12, h / 2 + 104, tw + 24, 30}, 0.4f, 6, {255, 220, 150, 200});
            DrawTextEx(font_, talk, {w / 2 - tw / 2, h / 2 + 108}, 20, 1, {30, 25, 20, 255});
        }
    }

    if (s.line && !s.inConversation) DrawSubtitle(*s.line);

    // Journal reminder / toast.
    if (s.journalUnlocked) {
        const char* j = s.journalUnread ? "J  Journal  (new entry)" : "J  Journal";
        Text(j, w - Measure(j, 20) - 24, 20, 20, s.journalUnread ? Color{255, 210, 120, 255} : Color{210, 210, 210, 220});
    }
    {
        const char* p = "Esc  Pause menu";
        Text(p, w - Measure(p, 20) - 24, s.journalUnlocked ? 46.0f : 20.0f, 20, {210, 210, 210, 200});
    }
    DrawToast();

    const std::string help = "WASD move  " + s.useKey + " use/talk  Z X C abilities  R wrestle  Hold G sleep  Hold " + s.timeKey +
                             (s.journalUnlocked ? " time  J journal  N note  F2-F7 campus  Esc pause" : " let time pass  F2-F7 explore the campus  Esc pause");
    Text(help.c_str(), 20, h - 32, 17, {220, 220, 220, 200});
}

void Hud::Plain(const char* text, float x, float y, float size, Color color) const
{
    DrawTextEx(font_, text, {x, y}, size, 1, color);
}

std::vector<std::string> Hud::WrapText(const std::string& text, float maxWidth, float size) const { return Wrap(text, maxWidth, font_, size); }

void Hud::DrawToast() const
{
    const float w = static_cast<float>(GetScreenWidth());
    if (toastTime_ > 0.0f) {
        const unsigned char a = static_cast<unsigned char>(255 * std::min(1.0f, toastTime_));
        const float tw = Measure(toast_.c_str(), 22);
        DrawRectangleRounded({w / 2 - tw / 2 - 18, 24, tw + 36, 40}, 0.4f, 6, {0, 0, 0, static_cast<unsigned char>(a * 0.6f)});
        Text(toast_.c_str(), w / 2 - tw / 2, 32, 22, {255, 225, 170, a});
    }
}

void Hud::DrawSubtitle(const ScriptLine& line) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float size = 26;
    const std::vector<std::string> lines = Wrap(line.text, w * 0.55f, font_, size);
    const float lineH = size + 4;
    const float boxH = 34 + lineH * lines.size();
    float maxW = Measure(line.speaker.c_str(), 20);
    for (const auto& l : lines) maxW = std::max(maxW, Measure(l.c_str(), size));
    const float y0 = h - 70 - boxH;
    DrawRectangleRounded({w / 2 - maxW / 2 - 22, y0, maxW + 44, boxH}, 0.2f, 6, {0, 0, 0, 160});
    Text(line.speaker.c_str(), w / 2 - Measure(line.speaker.c_str(), 20) / 2, y0 + 6, 20, SpeakerColor(line.speaker));
    float y = y0 + 30;
    for (const auto& l : lines) {
        Text(l.c_str(), w / 2 - Measure(l.c_str(), size) / 2, y, size, WHITE);
        y += lineH;
    }
}

void Hud::DrawEffects(const HudState& s) const
{
    const int w = GetScreenWidth(), h = GetScreenHeight();
    if (s.freeze > 0.0f) {
        // Frozen time: dark edges and faint scanlines.
        const unsigned char a = static_cast<unsigned char>(150 * s.freeze);
        DrawRectangleGradientV(0, 0, w, h / 4, {0, 0, 10, a}, {0, 0, 10, 0});
        DrawRectangleGradientV(0, h - h / 4, w, h / 4, {0, 0, 10, 0}, {0, 0, 10, a});
        for (int y = 0; y < h; y += 4) DrawRectangle(0, y, w, 1, {255, 255, 255, static_cast<unsigned char>(10 * s.freeze)});
        const char* t = "11:10";
        const float tw = Measure(t, 90);
        Text(t, w / 2.0f - tw / 2, h * 0.18f, 90, {255, 255, 255, static_cast<unsigned char>(90 * s.freeze)});
    }
    if (s.fade > 0.0f) DrawRectangle(0, 0, w, h, {0, 0, 0, static_cast<unsigned char>(255 * std::min(1.0f, s.fade))});
    if (s.glitch) {
        // Torn colour bands.
        for (int i = 0; i < 6; ++i) {
            const int y = static_cast<int>(std::fmod(GetTime() * 900.0 + i * 173.0, static_cast<double>(h)));
            DrawRectangle(0, y, w, 6 + i * 2, {static_cast<unsigned char>(i % 2 ? 255 : 40), 40, 255, 40});
        }
    }
    if (s.flash > 0.0f) {
        DrawRectangle(0, 0, w, h, {255, 252, 244, static_cast<unsigned char>(255 * std::min(1.0f, s.flash))});
    }
}

void Hud::DrawJournal(const Journal& journal, int scroll) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), {0, 0, 0, 150});

    // A paper page in the middle of the screen.
    const Rectangle page{w / 2 - 420, 60, 840, h - 120};
    DrawRectangleRounded(page, 0.02f, 6, {244, 238, 222, 255});
    for (float y = page.y + 90; y < page.y + page.height - 10; y += 34)
        DrawLine(static_cast<int>(page.x + 20), static_cast<int>(y), static_cast<int>(page.x + page.width - 20),
                 static_cast<int>(y), {190, 205, 225, 255});
    DrawLine(static_cast<int>(page.x + 70), static_cast<int>(page.y), static_cast<int>(page.x + 70),
             static_cast<int>(page.y + page.height), {225, 140, 140, 255});

    DrawTextEx(hand_, "My Journal", {page.x + 90, page.y + 22}, 40, 1, {40, 40, 90, 255});
    DrawTextEx(font_, TextFormat("Loops remembered: %d", journal.LoopsSurvived()), {page.x + page.width - 260, page.y + 36},
               20, 1, {120, 80, 70, 255});

    // Newest entries first.
    std::vector<const JournalEntry*> list;
    for (auto it = journal.Entries().rbegin(); it != journal.Entries().rend(); ++it) list.push_back(&*it);
    float y = page.y + 96;
    int skipped = 0;
    for (const JournalEntry* e : list) {
        if (skipped++ < scroll) continue;
        const Color ink = e->written ? Color{30, 60, 150, 255} : Color{40, 40, 50, 255};
        DrawTextEx(font_, TextFormat("Loop %d  -  %s", e->loop, e->time.c_str()), {page.x + 90, y}, 18, 1, {150, 70, 60, 255});
        y += 22;
        for (const std::string& l : Wrap(e->text, page.width - 140, hand_, 24)) {
            DrawTextEx(hand_, l.c_str(), {page.x + 90, y}, 24, 1, ink);
            y += 32;
        }
        y += 12;
        if (y > page.y + page.height - 60) break;
    }
    if (list.empty()) DrawTextEx(hand_, "(nothing yet)", {page.x + 90, y}, 24, 1, {120, 120, 120, 255});

    DrawTextEx(font_, "J / Esc close     Mouse wheel scroll     N write a note", {page.x + 90, page.y + page.height - 34}, 18,
               1, {110, 100, 90, 255});
}

void Hud::DrawDialogue(const std::string& speaker, const std::string& line, const std::vector<std::string>& choices,
                       int trust, bool revealing) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float boxW = std::min(1000.0f, w - 80);
    const std::vector<std::string> lines = Wrap(line, boxW - 60, font_, 25);
    const float boxH = 70 + lines.size() * 31.0f + (revealing ? 0 : 20 + choices.size() * 36.0f);
    const Rectangle box{w / 2 - boxW / 2, h - boxH - 30, boxW, boxH};
    DrawRectangleRounded(box, 0.06f, 8, {12, 12, 16, 215});
    DrawRectangleRoundedLinesEx(box, 0.06f, 8, 1.5f, {255, 220, 150, 90});

    Text(speaker.c_str(), box.x + 28, box.y + 14, 24, SpeakerColor(speaker));
    // Trust: small filled / empty pips.
    const float px = box.x + box.width - 150;
    Text("trust", px - 52, box.y + 18, 17, {170, 170, 170, 255});
    for (int i = 0; i < 5; ++i) {
        const Color c = i < trust ? Color{255, 200, 110, 255} : Color{80, 80, 90, 255};
        DrawCircle(static_cast<int>(px + i * 24), static_cast<int>(box.y + 28), 7, c);
    }

    float y = box.y + 52;
    for (const std::string& l : lines) {
        Text(l.c_str(), box.x + 30, y, 25, {240, 240, 240, 255});
        y += 31;
    }
    if (revealing) return;
    y += 14;
    for (size_t i = 0; i < choices.size(); ++i) {
        const Rectangle row{box.x + 20, y - 4, box.width - 40, 32};
        const bool hover = CheckCollisionPointRec(GetMousePosition(), row);
        if (hover) DrawRectangleRounded(row, 0.3f, 6, {255, 220, 150, 40});
        Text(TextFormat("%d.", static_cast<int>(i) + 1), box.x + 32, y, 22, {255, 210, 130, 255});
        Text(choices[i].c_str(), box.x + 64, y, 22, hover ? Color{255, 236, 200, 255} : Color{210, 210, 215, 255});
        y += 36;
    }
}

void Hud::DrawEnding(const std::string& title, const std::string& text, float time, bool canContinue,
                     const std::string& continueText) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const unsigned char a = static_cast<unsigned char>(255 * std::min(1.0f, time / 1.5f));
    DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), {250, 248, 240, a});
    const Color ink{40, 40, 50, a};
    const float tw = MeasureTextEx(font_, title.c_str(), 54, 2).x;
    DrawTextEx(font_, title.c_str(), {w / 2 - tw / 2, h * 0.25f}, 54, 2, ink);
    float y = h * 0.25f + 90;
    for (const std::string& l : Wrap(text, w * 0.6f, font_, 26)) {
        const float lw = MeasureTextEx(font_, l.c_str(), 26, 1).x;
        DrawTextEx(font_, l.c_str(), {w / 2 - lw / 2, y}, 26, 1, ink);
        y += 36;
    }
    if (canContinue) {
        const float cw = MeasureTextEx(font_, continueText.c_str(), 22, 1).x;
        DrawTextEx(font_, continueText.c_str(), {w / 2 - cw / 2, h * 0.82f}, 22, 1, {120, 110, 100, a});
    }
}

void Hud::DrawQuiz(const std::string& question, const std::string answers[3]) const
{
    const float w = static_cast<float>(GetScreenWidth());
    const Rectangle box{w / 2 - 360, 120, 720, 200};
    DrawRectangleRounded(box, 0.08f, 6, {245, 240, 225, 240});
    DrawTextEx(font_, "POP QUIZ", {box.x + 24, box.y + 14}, 22, 1, {170, 60, 50, 255});
    DrawTextEx(font_, question.c_str(), {box.x + 24, box.y + 44}, 24, 1, {30, 30, 40, 255});
    for (int i = 0; i < 3; ++i)
        DrawTextEx(font_, TextFormat("%d.  %s", i + 1, answers[i].c_str()), {box.x + 40, box.y + 88 + i * 34.0f}, 22, 1,
                   {40, 60, 140, 255});
}

namespace {
Rectangle PauseButton(int i)
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    return {w / 2 - 190, h * 0.36f + i * 76.0f, 380, 60};
}
} // namespace

int Hud::PauseHit(Vector2 point) const
{
    for (int i = 0; i < 4; ++i)
        if (CheckCollisionPointRec(point, PauseButton(i))) return i;
    return -1;
}

void Hud::DrawPause(int hovered) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), {0, 0, 0, 170});
    const float tw = Measure("PAUSED", 56);
    Text("PAUSED", w / 2 - tw / 2, h * 0.22f, 56, {255, 230, 180, 255});
    const char* labels[4] = {"Resume", "Settings", "Main menu", "Exit game"};
    const char* keys[4] = {"Esc", "2", "3", "4"};
    for (int i = 0; i < 4; ++i) {
        const Rectangle r = PauseButton(i);
        const bool on = i == hovered;
        DrawRectangleRounded(r, 0.3f, 8, on ? Color{255, 220, 150, 235} : Color{255, 255, 255, 28});
        const Color ink = on ? Color{30, 25, 20, 255} : Color{236, 236, 240, 255};
        const float lw = Measure(labels[i], 30);
        Text(labels[i], r.x + r.width / 2 - lw / 2, r.y + 13, 30, ink);
        Text(keys[i], r.x + 18, r.y + 20, 18, on ? Color{80, 60, 40, 255} : Color{150, 150, 160, 255});
    }
    const char* note = "Main menu lets you pick another mode.  Exit game closes the program.";
    Text(note, w / 2 - Measure(note, 18) / 2, h * 0.36f + 4 * 76.0f + 10, 18, {170, 170, 180, 255});
}

void Hud::DrawSwitchMenu(const bool power[4]) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const Rectangle box{w / 2 - 230, h / 2 - 140, 460, 270};
    DrawRectangleRounded(box, 0.08f, 6, {20, 20, 24, 230});
    Text("Switchboard", box.x + 24, box.y + 16, 26, {255, 220, 150, 255});
    const char* names[4] = {"Lights", "Ceiling fans", "Projector", "Air conditioning"};
    for (int i = 0; i < 4; ++i) {
        const float y = box.y + 66 + i * 42.0f;
        Text(TextFormat("%d   %s", i + 1, names[i]), box.x + 30, y, 22, WHITE);
        DrawRectangleRounded({box.x + 330, y, 90, 28}, 0.5f, 6, power[i] ? Color{70, 170, 90, 255} : Color{120, 50, 50, 255});
        Text(power[i] ? "ON" : "OFF", box.x + 358, y + 3, 20, WHITE);
    }
    Text("1-4 flip a switch     X / Esc close", box.x + 24, box.y + 236, 17, {170, 170, 170, 255});
}

void Hud::DrawDrawingHint() const
{
    const float w = static_cast<float>(GetScreenWidth());
    const char* t = "Drawing on the board:  hold left mouse to write     E / Esc to stop";
    const float tw = Measure(t, 20);
    DrawRectangleRounded({w / 2 - tw / 2 - 16, 100, tw + 32, 36}, 0.4f, 6, {0, 0, 0, 170});
    Text(t, w / 2 - tw / 2, 107, 20, {255, 230, 180, 255});
}

void Hud::DrawNoteInput(const std::string& text) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const Rectangle box{w / 2 - 400, h / 2 - 70, 800, 140};
    DrawRectangleRounded(box, 0.08f, 6, {244, 238, 222, 245});
    DrawTextEx(font_, "Write a note to yourself (it survives the reset):", {box.x + 24, box.y + 16}, 20, 1, {110, 80, 70, 255});
    const bool caret = std::fmod(GetTime(), 1.0) < 0.5;
    const std::string shown = text + (caret ? "_" : " ");
    DrawTextEx(hand_, shown.c_str(), {box.x + 24, box.y + 52}, 30, 1, {30, 60, 150, 255});
    DrawTextEx(font_, "Enter save     Esc cancel", {box.x + 24, box.y + 108}, 17, 1, {130, 120, 110, 255});
}
