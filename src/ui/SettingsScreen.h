#pragma once
// The settings page of the pause menu: sliders, switches and key rebinding.
// Changes apply immediately; the Game saves them when you leave the page.
#include "core/Settings.h"
#include "raylib.h"

#include <string>

class Hud;

class SettingsScreen {
public:
    SettingsScreen(Settings& settings, const Hud& hud) : s_(settings), hud_(hud) {}

    void Open();
    bool Update();                        // true once the player leaves the page
    void Draw() const;

    // Gives a key to an action. A key another action uses is swapped with it;
    // keys the game needs elsewhere are refused. Returns false if refused.
    static bool Rebind(Settings& s, Action a, int key);

private:
    static constexpr int kSliders = 6, kToggles = 2;
    struct Slider { const char* label; float* value; float min, max; };
    Slider SliderAt(int i) const;
    Rectangle SliderBar(int i) const;
    Rectangle ToggleBox(int i) const;
    Rectangle KeyBox(int i) const;
    Rectangle ResetButton() const;
    Rectangle BackButton() const;

    Settings& s_;
    const Hud& hud_;
    int dragging_ = -1;
    int waitingFor_ = -1;                 // the action that waits for a key press
    std::string message_;
};
