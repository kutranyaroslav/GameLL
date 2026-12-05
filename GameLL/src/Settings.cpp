#include "Settings.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

Settings &Settings::Get() {
    static Settings settings;
    return settings;
}

std::string Settings::FilePath() {
    fs::path folder;
#if defined(_WIN32)
    if (const char *appData = std::getenv("APPDATA")) { folder = fs::path(appData) / "GameLL"; }
#elif defined(__APPLE__)
    if (const char *home = std::getenv("HOME")) { folder = fs::path(home) / "Library/Application Support/GameLL"; }
#else
    if (const char *config = std::getenv("XDG_CONFIG_HOME"); config && *config) {
        folder = fs::path(config) / "GameLL";
    } else if (const char *home = std::getenv("HOME")) {
        folder = fs::path(home) / ".config/GameLL";
    }
#endif
    if (folder.empty()) { folder = fs::current_path(); }
    return (folder / "settings.cfg").string();
}

bool Settings::Load() {
    std::ifstream in(FilePath());
    if (!in) { return false; }
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        std::string key;
        long value = 0;
        if (!(fields >> key >> value)) { continue; }
        if (key == "fullscreen") { m_fullscreen = value != 0; }
        else if (key == "volume") { m_volume = static_cast<int>(std::clamp(value, 0L, 100L)); }
        else if (key == "vsync") { m_verticalSync = value != 0; }
        else if (key == "screen_shake") { m_screenShake = value != 0; }
        else if (key == "image_style") { m_imageStyle = static_cast<int>(std::clamp(value, 0L, 2L)); }
        else if (key == "shadows") { m_shadows = value != 0; }
        else if (key == "frame_limit") { m_frameLimit = static_cast<unsigned int>(std::clamp(value, 0L, 1000L)); }
    }
    return true;
}

bool Settings::Save() const {
    if (!m_savingEnabled) { return false; }
    const fs::path file = FilePath();
    std::error_code error;
    fs::create_directories(file.parent_path(), error);
    std::ofstream out(file, std::ios::trunc);
    if (!out) { return false; }
    out << "fullscreen " << (m_fullscreen ? 1 : 0) << '\n'
        << "volume " << m_volume << '\n'
        << "vsync " << (m_verticalSync ? 1 : 0) << '\n'
        << "frame_limit " << m_frameLimit << '\n'
        << "screen_shake " << (m_screenShake ? 1 : 0) << '\n'
        << "image_style " << m_imageStyle << '\n'
        << "shadows " << (m_shadows ? 1 : 0) << '\n';
    return static_cast<bool>(out);
}
