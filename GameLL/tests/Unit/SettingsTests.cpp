#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>

#include "Settings.h"

namespace fs = std::filesystem;

// Points the settings file at a temporary folder for one test.
class SettingsTest : public ::testing::Test {
protected:
    void SetUp() override {
        m_folder = fs::temp_directory_path() / ("gamell-settings-" + std::to_string(std::rand()));
        fs::create_directories(m_folder);
#if defined(_WIN32)
        _putenv_s("APPDATA", m_folder.string().c_str());
#elif defined(__APPLE__)
        setenv("HOME", m_folder.string().c_str(), 1);
#else
        setenv("XDG_CONFIG_HOME", m_folder.string().c_str(), 1);
#endif
    }

    void TearDown() override {
        std::error_code error;
        fs::remove_all(m_folder, error);
    }

    fs::path m_folder;
};

TEST_F(SettingsTest, FileLivesInAGameLLFolder) {
    const fs::path file = Settings::FilePath();
    EXPECT_EQ(file.filename(), "settings.cfg");
    EXPECT_EQ(file.parent_path().filename(), "GameLL");
}

TEST_F(SettingsTest, MissingFileKeepsDefaults) {
    Settings settings;
    EXPECT_FALSE(settings.Load());
    EXPECT_FALSE(settings.m_fullscreen);
    EXPECT_EQ(settings.m_volume, 100);
    EXPECT_TRUE(settings.m_verticalSync);
}

TEST_F(SettingsTest, SaveThenLoadRoundTrips) {
    Settings saved;
    saved.m_fullscreen = true;
    saved.m_volume = 25;
    saved.m_verticalSync = false;
    saved.m_frameLimit = 144;
    ASSERT_TRUE(saved.Save());

    Settings loaded;
    ASSERT_TRUE(loaded.Load());
    EXPECT_TRUE(loaded.m_fullscreen);
    EXPECT_EQ(loaded.m_volume, 25);
    EXPECT_FALSE(loaded.m_verticalSync);
    EXPECT_EQ(loaded.m_frameLimit, 144u);
}

TEST_F(SettingsTest, BadValuesAreClampedOrIgnored) {
    fs::create_directories(fs::path(Settings::FilePath()).parent_path());
    std::ofstream(Settings::FilePath()) << "volume 250\nunknown_key 3\nvsync\nframe_limit -5\n";
    Settings settings;
    ASSERT_TRUE(settings.Load());
    EXPECT_EQ(settings.m_volume, 100);
    EXPECT_TRUE(settings.m_verticalSync);
    EXPECT_EQ(settings.m_frameLimit, 0u);
}

TEST_F(SettingsTest, SavingCanBeDisabled) {
    Settings settings;
    settings.SetSavingEnabled(false);
    EXPECT_FALSE(settings.Save());
    EXPECT_FALSE(fs::exists(Settings::FilePath()));
}

TEST_F(SettingsTest, ImageStyleDefaultsToRetroAndIsClamped) {
    EXPECT_EQ(Settings().m_imageStyle, 2);
    fs::create_directories(fs::path(Settings::FilePath()).parent_path());
    std::ofstream(Settings::FilePath()) << "image_style 7\n";
    Settings settings;
    ASSERT_TRUE(settings.Load());
    EXPECT_EQ(settings.m_imageStyle, 2);
}
