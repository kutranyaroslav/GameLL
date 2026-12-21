#include "dev/Profiler.h"
#include "Game.h"
#include "Settings.h"

#include <cstring>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
    // The Windows build has no console, so an uncaught exception used to close
    // the game without a word. Say what happened and keep a record of it.
    void ReportFatal(const std::string &i_what) {
        const std::filesystem::path log = std::filesystem::path(Settings::FilePath()).parent_path() / "crash.log";
        std::error_code error;
        std::filesystem::create_directories(log.parent_path(), error);
        const std::time_t now = std::time(nullptr);
        const std::tm local = Utils::LocalTime(now);
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
        std::ofstream(log, std::ios::app) << stamp << "  " << i_what << '\n';
        std::cerr << "GameLL stopped: " << i_what << "\nDetails were written to " << log.string() << std::endl;
#if defined(_WIN32)
        const std::string message = "GameLL stopped because of an error:\n\n" + i_what +
                                    "\n\nDetails were written to\n" + log.string();
        MessageBoxA(nullptr, message.c_str(), "GameLL", MB_OK | MB_ICONERROR);
#endif
    }

    int Run(int argc, char **argv) {
        GAMELL_PROFILE_THREAD("GameLL / Main");
        Game game;
        for (int i = 1; i < argc; ++i) {
            if (std::strcmp(argv[i], "--smoke") == 0 && i + 1 < argc) {
                if (!game.SetSmokeScript(argv[++i])) {
                    std::cerr << "Invalid --smoke script: " << argv[i] << std::endl;
                    return 2;
                }
            } else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
                game.SetMapSeed(static_cast<std::uint32_t>(std::strtoul(argv[++i], nullptr, 10)));
            } else if (std::strcmp(argv[i], "--map") == 0 && i + 1 < argc) {
                if (!game.SetStartMap(argv[++i])) {
                    std::cerr << "No such map: Assets/maps/" << argv[i] << ".map" << std::endl;
                    return 2;
                }
            }
        }
        while (!game.getWindow()->IsDone()) {
            GAMELL_PROFILE_BEGIN_FRAME();
            {
                GAMELL_PROFILE_SCOPE("Frame");
                game.Update();
                game.Render();
                game.LateUpdate();
            }
            GAMELL_PROFILE_FRAME();
        }
        if (game.IsSmokeRunning()) {
            // Something closed the game (a Quit selected by mistake, say) before the
            // script was done: fail the run instead of passing it unnoticed.
            std::cerr << "Smoke script ended early: the game closed before its last step" << std::endl;
            return 3;
        }
        return 0;
    }
}

int main(int argc, char **argv) {
    try {
        return Run(argc, argv);
    } catch (const std::exception &e) {
        ReportFatal(e.what());
    } catch (...) {
        ReportFatal("unknown error");
    }
    return 1;
}
