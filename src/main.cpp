// =============================================================================
//  PERIOD ZERO
//  Entry point. All the real work happens inside the Game class.
//
//  Optional: "--shot N" opens camera preset N, saves shot_N.png and quits
//  (handy for checking the look of the room without playing).
//  "--delay S" waits S seconds before the screenshot (default 2.5).
//  "--talk" (with --shot) starts talking to whoever the camera looks at.
//  "--at M" starts the loop M minutes after 11:00 (e.g. --at 9.9).
// =============================================================================
#include "core/Game.h"

#include <cstdlib>
#include <cstring>

int main(int argc, char** argv)
{
    int shotPreset = -1;
    float startMinute = 0.0f;
    float shotDelay = 2.5f;
    bool autoTalk = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc) shotPreset = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--at") == 0 && i + 1 < argc) startMinute = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--talk") == 0) autoTalk = true;
        else if (std::strcmp(argv[i], "--delay") == 0 && i + 1 < argc) shotDelay = static_cast<float>(std::atof(argv[++i]));
    }

    Game game(shotPreset, startMinute, shotDelay, autoTalk);
    game.Run();
    return 0;
}
