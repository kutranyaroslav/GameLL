#pragma once
#include <string>

// Player settings that survive a restart, stored as "key value" lines in
// settings.cfg in the user's configuration folder:
//   Windows: %APPDATA%/GameLL   macOS: ~/Library/Application Support/GameLL
//   Linux:   $XDG_CONFIG_HOME/GameLL or ~/.config/GameLL
struct Settings {
    bool m_fullscreen = false;
    int m_volume = 100;          // global volume, 0-100
    bool m_verticalSync = true;  // match the display refresh rate
    unsigned int m_frameLimit = 0; // frames per second cap when vertical sync is off; 0 = none
    bool m_screenShake = true;   // camera shake on hits
    int m_imageStyle = 2;        // 2 retro (low-res pixels, cold, dithered CRT), 1 realistic, 0 classic colours
    bool m_shadows = true;       // walls block light and cast shadows

    // The one instance the game uses.
    static Settings &Get();

    // Reads the file if it exists; unknown keys and bad values keep their defaults.
    bool Load();

    // Writes the file, creating its folder. Does nothing while saving is disabled.
    bool Save() const;

    // Scripted runs and tests must not overwrite the player's settings.
    void SetSavingEnabled(bool i_enabled) { m_savingEnabled = i_enabled; }

    // False in smoke runs: nothing the player owns (settings, controls) is written.
    bool IsSavingEnabled() const { return m_savingEnabled; }

    static std::string FilePath();

private:
    bool m_savingEnabled = true;
};
