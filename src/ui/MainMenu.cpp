#include "ui/MainMenu.h"

#include "modes/GameMode.h"

#include <cmath>

namespace {
Font LoadOr(const char* path, int size, bool& owned)
{
    owned = false;
    if (!FileExists(path)) return GetFontDefault();
    Font f = LoadFontEx(path, size, nullptr, 0);
    if (f.texture.id == 0) return GetFontDefault();
    SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    owned = true;
    return f;
}
} // namespace

MainMenu::MainMenu()
{
    title_ = LoadOr("C:/Windows/Fonts/segoeuib.ttf", 96, ownsTitle_);
    text_ = LoadOr("C:/Windows/Fonts/segoeui.ttf", 32, ownsText_);
}

MainMenu::~MainMenu()
{
    if (ownsTitle_) UnloadFont(title_);
    if (ownsText_) UnloadFont(text_);
}

int MainMenu::Run()
{
    EnableCursor();
    int selected = 0;
    const int count = static_cast<int>(AllModes().size());
    while (!WindowShouldClose()) {
        const float h = static_cast<float>(GetScreenHeight());
        int hovered = -1;
        for (int i = 0; i < count; ++i) {
            const Rectangle row{80, h * 0.36f + i * 58.0f, 420, 50};
            if (CheckCollisionPointRec(GetMousePosition(), row)) hovered = i;
        }
        if (hovered >= 0) selected = hovered;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) selected = (selected + 1) % count;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) selected = (selected + count - 1) % count;
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || (hovered >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)))
            return selected;
        if (IsKeyPressed(KEY_ESCAPE)) return -1;
        Draw(selected, hovered);
    }
    return -1;
}

void MainMenu::Draw(int selected, int) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float t = static_cast<float>(GetTime());
    BeginDrawing();
    // Classroom colours: pale blue wall fading into cream.
    DrawRectangleGradientV(0, 0, static_cast<int>(w), static_cast<int>(h), {28, 34, 46, 255}, {12, 12, 16, 255});
    // A slowly turning clock face in the background, stuck just before 11:10.
    const Vector2 c{w * 0.74f, h * 0.46f};
    DrawCircleV(c, h * 0.3f, {32, 38, 52, 255});
    DrawRing(c, h * 0.3f - 8, h * 0.3f, 0, 360, 64, {70, 60, 50, 255});
    for (int i = 0; i < 12; ++i) {
        const float a = i * 30.0f * DEG2RAD;
        DrawLineEx({c.x + std::sin(a) * h * 0.25f, c.y - std::cos(a) * h * 0.25f},
                   {c.x + std::sin(a) * h * 0.28f, c.y - std::cos(a) * h * 0.28f}, 5, {120, 120, 130, 255});
    }
    const float minute = (9.9f + 0.06f * std::sin(t * 2.0f)) * 6.0f * DEG2RAD;   // trembling at 11:10
    DrawLineEx(c, {c.x + std::sin(11.16f * 30 * DEG2RAD) * h * 0.14f, c.y - std::cos(11.16f * 30 * DEG2RAD) * h * 0.14f}, 9,
               {200, 200, 205, 255});
    DrawLineEx(c, {c.x + std::sin(minute) * h * 0.24f, c.y - std::cos(minute) * h * 0.24f}, 6, {200, 200, 205, 255});
    DrawCircleV(c, 10, {200, 60, 50, 255});

    DrawTextEx(title_, "PERIOD ZERO", {80, h * 0.1f}, 96, 2, {245, 235, 210, 255});
    DrawTextEx(text_, "Every object that is created must one day be destroyed.", {84, h * 0.1f + 100}, 26, 1,
               {170, 175, 190, 255});

    const auto& modes = AllModes();
    for (size_t i = 0; i < modes.size(); ++i) {
        const Rectangle row{80, h * 0.36f + i * 58.0f, 420, 50};
        const bool on = static_cast<int>(i) == selected;
        DrawRectangleRounded(row, 0.3f, 6, on ? Color{255, 220, 150, 230} : Color{255, 255, 255, 18});
        DrawTextEx(text_, modes[i].name, {row.x + 22, row.y + 9}, 30, 1, on ? Color{30, 25, 20, 255} : Color{220, 220, 225, 255});
    }
    // Description of the selected mode.
    const float y = h * 0.36f + modes.size() * 58.0f + 20;
    DrawTextEx(text_, modes[static_cast<size_t>(selected)].blurb, {84, y}, 22, 1, {200, 200, 210, 255});
    DrawTextEx(text_, "Up / Down or mouse to choose     Enter to start     Esc to quit", {84, h - 50}, 20, 1,
               {130, 130, 140, 255});
    EndDrawing();
}
