// =============================================================================
//  THE LOOP - Escape Your Own Reality
//  Entry point. All the real work happens inside the Game class.
//
//  Optional: "--shot N" opens camera preset N, saves shot_N.png and quits
//  (handy for checking the look of the room without playing).
// =============================================================================
#include "core/Game.h"

#include <cstdlib>
#include <cstring>

int main(int argc, char** argv)
{
    int shotPreset = -1;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--shot") == 0 && i + 1 < argc) {
            shotPreset = std::atoi(argv[++i]);
        }
    }

    Game game(shotPreset);
    game.Run();
    return 0;
}
