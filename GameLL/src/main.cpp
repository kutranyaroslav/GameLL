#include "Game.h"

#include <cstring>
#include <iostream>

int main(int argc, char **argv) {
    Game game;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--smoke") == 0 && i + 1 < argc) {
            if (!game.SetSmokeScript(argv[++i])) {
                std::cerr << "Invalid --smoke script: " << argv[i] << std::endl;
                return 2;
            }
        }
    }
    while (!game.getWindow()->IsDone()) {
        game.Update();
        game.Render();
        game.LateUpdate();
    }

    return 0;
}
