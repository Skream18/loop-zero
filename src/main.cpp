// =============================================================================
//  PERIOD ZERO
//  Entry point: opens the window, shows the main menu, runs the chosen mode,
//  and comes back to the menu when you pick "Main menu" or finish a mode.
//
//  Testing options (all optional; any of them skips the menu):
//    --shot N      open camera preset N, save shot_N.png and quit
//    --delay S     wait S seconds before the screenshot (default 2.5)
//    --at M        start the loop M minutes after 11:00 (e.g. --at 9.9)
//    --talk        start talking to whoever the camera looks at
//    --possess I   start as student I (0 Abdur, 1 Fahad, 2 Sami)
//    --chaos V     start with the chaos meter at V
//    --power fpla  switch off f=fans p=projector l=lights a=AC
//    --mode I      0 Story, 1 Horror, 2 Sandbox, 3 Detective, 4 Exam Rush, 5 Impostor
//    --area 1-6    start in a campus area (6 = inside Block III);  --spot X Z YAW places you there
//    --hour H      campus time of day (e.g. 18.5);  --roam hold,throw,aim,map,stats,drive,cockpit,gas,turn
//    --autotest N  plays through the controls, prints PASS/FAIL (1 walking, 2 vehicles,
//                  3 people, 4 interiors, 5 games; no number = all)
//    --game GO     start a game: G = 0 cricket, 1 football, 2 penalties, 3 volleyball; O = option
//                  (use with --area 1 or 2; --roam auto lets the computer play for you)
//    --flags a,b   pre-learn facts ("!flag" sets a this-loop flag)
// =============================================================================
#include "core/Game.h"
#include "ui/MainMenu.h"

#include <cstdlib>
#include <cstring>
#include <memory>

int main(int argc, char** argv)
{
    TestOptions o;
    int exitCode = 0;
    bool skipMenu = false;
    for (int i = 1; i < argc; ++i) {
        const bool more = i + 1 < argc;
        skipMenu = true;
        if (std::strcmp(argv[i], "--shot") == 0 && more) o.shotPreset = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--at") == 0 && more) o.startMinute = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--delay") == 0 && more) o.shotDelay = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--talk") == 0) o.autoTalk = true;
        else if (std::strcmp(argv[i], "--possess") == 0 && more) o.possess = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--chaos") == 0 && more) o.chaos = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--power") == 0 && more) o.power = argv[++i];
        else if (std::strcmp(argv[i], "--mode") == 0 && more) o.mode = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--flags") == 0 && more) o.flags = argv[++i];
        else if (std::strcmp(argv[i], "--loop") == 0 && more) o.loop = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--area") == 0 && more) o.area = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--hour") == 0 && more) o.hour = static_cast<float>(std::atof(argv[++i]));
        else if (std::strcmp(argv[i], "--roam") == 0 && more) o.roam = argv[++i];
        else if (std::strcmp(argv[i], "--game") == 0 && more) o.game = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--autotest") == 0) {
            o.autoTest = true;
            if (more && argv[i + 1][0] != '-') o.testPart = std::atoi(argv[++i]);
        }
        else if (std::strcmp(argv[i], "--spot") == 0 && i + 3 < argc) {
            o.hasSpot = true;
            o.spotX = static_cast<float>(std::atof(argv[++i]));
            o.spotZ = static_cast<float>(std::atof(argv[++i]));
            o.spotYaw = static_cast<float>(std::atof(argv[++i]));
        }
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1600, 900, "PERIOD ZERO");
    SetExitKey(KEY_NULL);   // Esc is handled by the game (pause menu)
    SetTargetFPS(144);
    InitAudioDevice();      // all sounds are generated in code (see audio/Synth)

    {
        auto menu = std::make_unique<MainMenu>();
        while (!WindowShouldClose()) {
            if (!skipMenu) {
                const int mode = menu->Run();
                if (mode < 0) break;
                o.mode = mode;
            }
            bool again = false;
            {
                Game game(o);
                game.Run();
                exitCode = game.ExitCode();
                again = game.BackToMenu();
            }
            if (!again || skipMenu) break;
        }
    }
    CloseAudioDevice();
    CloseWindow();
    return exitCode;
}
