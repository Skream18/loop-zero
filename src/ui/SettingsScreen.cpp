#include "ui/SettingsScreen.h"

#include "ui/Hud.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace {
Vector2 Origin() { return {GetScreenWidth() / 2.0f - 520.0f, std::max(96.0f, GetScreenHeight() / 2.0f - 246.0f)}; }
} // namespace

SettingsScreen::Slider SettingsScreen::SliderAt(int i) const
{
    switch (i) {
    case 0: return {"Master volume", &s_.masterVolume, 0.0f, 1.0f};
    case 1: return {"Sound effects", &s_.sfxVolume, 0.0f, 1.0f};
    case 2: return {"Ambient sound", &s_.ambientVolume, 0.0f, 1.0f};
    case 3: return {"Mouse sensitivity", &s_.mouseSensitivity, 0.2f, 3.0f};
    case 4: return {"Field of view", &s_.fov, 50.0f, 100.0f};
    default: return {"Day length (min)", &s_.dayMinutes, 2.0f, 60.0f};
    }
}

Rectangle SettingsScreen::SliderBar(int i) const { const Vector2 o = Origin(); return {o.x + 210, o.y + 52 + i * 52.0f, 200, 24}; }
Rectangle SettingsScreen::ToggleBox(int i) const { const Vector2 o = Origin(); return {o.x + 210, o.y + 370 + i * 48.0f, 76, 30}; }
Rectangle SettingsScreen::KeyBox(int i) const { const Vector2 o = Origin(); return {o.x + 800, o.y + 46 + i * 48.0f, 220, 36}; }
Rectangle SettingsScreen::ResetButton() const { const Vector2 o = Origin(); return {o.x + 250, o.y + 500, 250, 48}; }
Rectangle SettingsScreen::BackButton() const { const Vector2 o = Origin(); return {o.x + 540, o.y + 500, 250, 48}; }

void SettingsScreen::Open()
{
    dragging_ = waitingFor_ = -1;
    message_ = "Click a key on the right, then press the new one.";
}

bool SettingsScreen::Rebind(Settings& s, Action a, int key)
{
    // Keys with a fixed job: pause, journal, abilities, map, number choices...
    static const int reserved[] = {KEY_ESCAPE, KEY_J, KEY_N, KEY_M, KEY_Q, KEY_Z, KEY_X, KEY_C, KEY_R, KEY_G, KEY_K, KEY_P,
                                   KEY_TAB, KEY_GRAVE, KEY_ZERO, KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_FIVE, KEY_SIX,
                                   KEY_SEVEN, KEY_EIGHT, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F9, KEY_H, KEY_L};
    if (std::find(std::begin(reserved), std::end(reserved), key) != std::end(reserved)) return false;
    int& mine = s.keys[static_cast<int>(a)];
    for (int& other : s.keys)
        if (&other != &mine && other == key) other = mine;
    mine = key;
    return true;
}

bool SettingsScreen::Update()
{
    const Vector2 m = GetMousePosition();
    if (waitingFor_ >= 0) {
        const int key = GetKeyPressed();
        if (key == 0) return false;
        const Action a = static_cast<Action>(waitingFor_);
        if (key == KEY_ESCAPE) message_ = "Cancelled.";
        else if (Rebind(s_, a, key)) message_ = std::string(Settings::ActionName(a)) + " is now " + Settings::KeyName(key) + ".";
        else message_ = Settings::KeyName(key) + " already has a fixed job in the game. Pick another key.";
        waitingFor_ = -1;
        return false;
    }
    if (IsKeyPressed(KEY_ESCAPE)) return true;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < kSliders; ++i) {
            Rectangle r = SliderBar(i);
            r.x -= 10;
            r.width += 20;
            if (CheckCollisionPointRec(m, r)) dragging_ = i;
        }
        if (CheckCollisionPointRec(m, ToggleBox(0))) s_.invertY = !s_.invertY;
        if (CheckCollisionPointRec(m, ToggleBox(1))) s_.shadows = !s_.shadows;
        for (int i = 0; i < kActionCount; ++i)
            if (CheckCollisionPointRec(m, KeyBox(i))) {
                waitingFor_ = i;
                message_ = std::string("Press a key for \"") + Settings::ActionName(static_cast<Action>(i)) + "\"   (Esc cancels)";
                while (GetKeyPressed() != 0) {}
            }
        if (CheckCollisionPointRec(m, ResetButton())) {
            s_.ResetDefaults();
            message_ = "Everything is back to the defaults.";
        }
        if (CheckCollisionPointRec(m, BackButton())) return true;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) dragging_ = -1;
    if (dragging_ >= 0) {
        const Slider s = SliderAt(dragging_);
        const Rectangle r = SliderBar(dragging_);
        *s.value = s.min + (s.max - s.min) * std::clamp((m.x - r.x) / r.width, 0.0f, 1.0f);
    }
    return false;
}

void SettingsScreen::Draw() const
{
    const Vector2 o = Origin(), m = GetMousePosition();
    const Color gold{255, 220, 150, 255}, dim{190, 192, 200, 255};
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), {0, 0, 0, 190});
    DrawRectangleRounded({o.x - 30, o.y - 84, 1100, 660}, 0.03f, 8, {24, 26, 34, 240});
    hud_.Text("SETTINGS", o.x, o.y - 68, 42, {255, 230, 180, 255});
    hud_.Text("Sound, view and day", o.x, o.y + 4, 22, gold);
    hud_.Text("Controls", o.x + 580, o.y + 4, 22, gold);

    for (int i = 0; i < kSliders; ++i) {
        const Slider s = SliderAt(i);
        const Rectangle r = SliderBar(i);
        const float t = std::clamp((*s.value - s.min) / (s.max - s.min), 0.0f, 1.0f);
        hud_.Text(s.label, o.x, r.y, 21, WHITE);
        DrawRectangleRounded({r.x, r.y + 8, r.width, 8}, 1, 6, {80, 84, 100, 255});
        DrawRectangleRounded({r.x, r.y + 8, std::max(8.0f, r.width * t), 8}, 1, 6, gold);
        DrawCircleV({r.x + r.width * t, r.y + 12}, 10, dragging_ == i ? WHITE : gold);
        const char* v = i < 3 ? TextFormat("%.0f%%", *s.value * 100) : i == 3 ? TextFormat("%.2fx", *s.value) : TextFormat("%.0f", *s.value);
        hud_.Text(v, r.x + r.width + 22, r.y, 20, dim);
    }
    const char* names[kToggles] = {"Invert mouse Y", "Sun shadows"};
    const bool on[kToggles] = {s_.invertY, s_.shadows};
    for (int i = 0; i < kToggles; ++i) {
        const Rectangle r = ToggleBox(i);
        hud_.Text(names[i], o.x, r.y + 4, 21, WHITE);
        DrawRectangleRounded(r, 1, 8, on[i] ? Color{74, 160, 96, 255} : Color{80, 84, 100, 255});
        DrawCircleV({on[i] ? r.x + r.width - 15 : r.x + 15, r.y + 15}, 11, WHITE);
        hud_.Text(on[i] ? "On" : "Off", r.x + 90, r.y + 4, 20, dim);
    }
    for (int i = 0; i < kActionCount; ++i) {
        const Rectangle r = KeyBox(i);
        const bool wait = waitingFor_ == i, hover = CheckCollisionPointRec(m, r);
        hud_.Text(Settings::ActionName(static_cast<Action>(i)), o.x + 580, r.y + 7, 21, WHITE);
        DrawRectangleRounded(r, 0.3f, 6, wait ? gold : hover ? Color{90, 96, 118, 255} : Color{56, 60, 76, 255});
        const std::string k = wait ? "Press a key..." : Settings::KeyName(s_.keys[i]);
        const float tw = hud_.Measure(k.c_str(), 20);
        hud_.Plain(k.c_str(), r.x + r.width / 2 - tw / 2, r.y + 8, 20, wait ? Color{30, 25, 20, 255} : WHITE);
    }
    hud_.Text(message_.c_str(), o.x + 520 - hud_.Measure(message_.c_str(), 19) / 2, o.y + 464, 19, dim);
    const std::pair<Rectangle, const char*> buttons[] = {{ResetButton(), "Reset to defaults"}, {BackButton(), "Back   (Esc)"}};
    for (const auto& b : buttons) {
        const bool hover = CheckCollisionPointRec(m, b.first);
        DrawRectangleRounded(b.first, 0.3f, 8, hover ? gold : Color{56, 60, 76, 255});
        const float tw = hud_.Measure(b.second, 24);
        hud_.Plain(b.second, b.first.x + b.first.width / 2 - tw / 2, b.first.y + 11, 24, hover ? Color{30, 25, 20, 255} : WHITE);
    }
}
