// =============================================================================
//  PERIOD ZERO
//  Entry point. All the real work happens inside the Game class.
//
//  Testing options (all optional):
//    --shot N      open camera preset N, save shot_N.png and quit
//    --delay S     wait S seconds before the screenshot (default 2.5)
//    --at M        start the loop M minutes after 11:00 (e.g. --at 9.9)
//    --talk        start talking to whoever the camera looks at
//    --possess I   start as student I (0 Abdur, 1 Fahad, 2 Sami)
//    --chaos V     start with the chaos meter at V
//    --power fpla  switch off f=fans p=projector l=lights a=AC
// =============================================================================
#include "core/Game.h"

#include <cstdlib>
#include <cstring>

int main(int argc, char** argv)
{
    TestOptions o;
    for (int i = 1; i < argc; ++i) {
        const bool more = i + 1 < argc;
        if (std::strcmp(argv[i], "--shot") == 0 && more) o.shotPreset = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--at") == 0 && more) o.startMinute = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--delay") == 0 && more) o.shotDelay = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--talk") == 0) o.autoTalk = true;
        else if (std::strcmp(argv[i], "--possess") == 0 && more) o.possess = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--chaos") == 0 && more) o.chaos = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--power") == 0 && more) o.power = argv[++i];
    }

    Game game(o);
    game.Run();
    return 0;
}
