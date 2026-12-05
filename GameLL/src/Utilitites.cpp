#include "Utilitites.h"

#include <cstdlib>
#include <filesystem>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <climits>
#endif

namespace fs = std::filesystem;

namespace {
    fs::path ExecutableDirectory() {
#if defined(_WIN32)
        std::vector<wchar_t> buffer(MAX_PATH);
        for (;;) {
            const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
            if (length == 0) { return {}; }
            if (length < buffer.size()) { return fs::path(std::wstring(buffer.data(), length)).parent_path(); }
            buffer.resize(buffer.size() * 2);
        }
#elif defined(__APPLE__)
        char buffer[PATH_MAX];
        uint32_t size = sizeof(buffer);
        if (_NSGetExecutablePath(buffer, &size) != 0) { return {}; }
        std::error_code error;
        const fs::path resolved = fs::canonical(buffer, error);
        return error ? fs::path(buffer).parent_path() : resolved.parent_path();
#else
        std::error_code error;
        const fs::path self = fs::read_symlink("/proc/self/exe", error);
        return error ? fs::path() : self.parent_path();
#endif
    }

    bool IsGameRoot(const fs::path &i_dir) {
        std::error_code error;
        return fs::is_directory(i_dir / "nav", error) && fs::is_directory(i_dir / "Assets", error);
    }

    // Checks i_start, its parents, and a GameLL/ child of each (the repository root
    // holds the game in GameLL/).
    fs::path FindGameRoot(fs::path i_start) {
        for (int depth = 0; depth < 8 && !i_start.empty(); ++depth) {
            if (IsGameRoot(i_start)) { return i_start; }
            if (IsGameRoot(i_start / "GameLL")) { return i_start / "GameLL"; }
            if (!i_start.has_parent_path() || i_start.parent_path() == i_start) { break; }
            i_start = i_start.parent_path();
        }
        return {};
    }

    std::string WithTrailingSlash(const fs::path &i_path) {
        std::string result = i_path.generic_string();
        if (result.empty() || result.back() != '/') { result += '/'; }
        return result;
    }

    std::string ResolveGameRoot() {
        if (const char *overridePath = std::getenv("GAMELL_ROOT")) {
            if (*overridePath != '\0') { return WithTrailingSlash(fs::path(overridePath)); }
        }
        fs::path root = FindGameRoot(ExecutableDirectory());
        if (root.empty()) {
            std::error_code error;
            root = FindGameRoot(fs::current_path(error));
        }
        if (root.empty()) {
            std::cerr << "! Could not find the game data folder (nav/ and Assets/). "
                    "Set GAMELL_ROOT to the GameLL folder." << std::endl;
            std::error_code error;
            root = fs::current_path(error);
        }
        return WithTrailingSlash(root);
    }
}

namespace Utils {
    std::string GetWorkingDirectory() {
        static const std::string root = ResolveGameRoot();
        return root;
    }

    std::tm LocalTime(std::time_t i_time) {
        std::tm result{};
#if defined(_WIN32)
        localtime_s(&result, &i_time);
#else
        localtime_r(&i_time, &result);
#endif
        return result;
    }
}
