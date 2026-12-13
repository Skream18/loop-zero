#pragma once
// Title screen: pick a game mode (or quit).
#include "raylib.h"

class MainMenu {
public:
    MainMenu();
    ~MainMenu();
    MainMenu(const MainMenu&) = delete;
    MainMenu& operator=(const MainMenu&) = delete;

    // Runs until the player picks a mode. Returns the mode index, or -1 to quit.
    int Run();

private:
    void Draw(int selected, int hovered) const;

    Font title_{};
    Font text_{};
    bool ownsTitle_ = false, ownsText_ = false;
};
