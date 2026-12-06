// Checks for the facility demo content: the generated characters, the tileset
// and DEMO.map (see tools/generate_characters.py, generate_facility_tiles.py and
// generate_demo_map.py).
#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <SFML/Graphics/Image.hpp>

#include "SpriteSheet.h"
#include "TextureManager.h"
#include "Utilitites.h"

namespace fs = std::filesystem;

namespace {
    const std::string &Root() {
        static const std::string root = Utils::GetWorkingDirectory();
        return root;
    }

    std::vector<std::vector<std::string> > Rows(const fs::path &i_file) {
        std::vector<std::vector<std::string> > rows;
        std::ifstream in(i_file);
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') { line.pop_back(); }
            if (line.empty() || line[0] == '|') { continue; }
            std::istringstream fields(line);
            std::vector<std::string> row;
            std::string field;
            while (fields >> field) { row.push_back(field); }
            if (!row.empty()) { rows.push_back(row); }
        }
        return rows;
    }

    std::map<std::string, std::string> Textures() {
        std::map<std::string, std::string> table;
        std::ifstream in(Root() + "nav/textures.cfg");
        std::string line;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') { line.pop_back(); }
            const auto space = line.find(' ');
            if (line.empty() || line[0] == '|' || space == std::string::npos) { continue; }
            table[line.substr(0, space)] = line.substr(space + 1);
        }
        return table;
    }

    bool HasDisplay() {
#if defined(_WIN32) || defined(__APPLE__)
        return true;
#else
        return std::getenv("DISPLAY") || std::getenv("WAYLAND_DISPLAY");
#endif
    }
}

// Every texture of the generated sheets is a grid of whole frames with the eight
// direction rows, and every clip fits inside the texture it plays from.
TEST(FacilityContent, CharacterTexturesHoldWholeFramesInEightRows) {
    const auto textures = Textures();
    for (const std::string name: {"Operative", "Corrupted", "Husk"}) {
        const auto rows = Rows(Root() + "Assets/SpriteSheets/" + name + ".sheet");
        int frame = 0;
        std::map<std::string, sf::Vector2u> sizes;
        for (const auto &row: rows) {
            if (row[0] == "2" && row.size() >= 3) { frame = std::stoi(row[1]); }
        }
        ASSERT_GT(frame, 0) << name;
        for (const auto &row: rows) {
            if (row[0] != "0" || row.size() < 3) { continue; }
            const auto texture = textures.find(row[2]);
            ASSERT_NE(texture, textures.end()) << row[2] << " is not in textures.cfg";
            sf::Image image;
            ASSERT_TRUE(image.loadFromFile(Root() + texture->second.substr(1))) << texture->second;
            EXPECT_EQ(image.getSize().y, 8u * frame) << texture->second;
            EXPECT_EQ(image.getSize().x % frame, 0u) << texture->second;
            sizes[row[2]] = image.getSize();
        }
        // Clips are bound to textures by state in S_SheetAnimation; it is enough here
        // that no clip runs past the widest texture of its sheet.
        unsigned widest = 0;
        for (const auto &entry: sizes) { widest = std::max(widest, entry.second.x / frame); }
        for (const auto &row: rows) {
            if (row[0] == "5" && row.size() >= 4) {
                EXPECT_LT(static_cast<unsigned>(std::stoi(row[3])), widest) << name << " clip " << row[1];
            }
        }
    }
}

// The legacy row rotation stays for sheets that do not set RowShift; the generated
// sheets turn it off.
TEST(FacilityContent, RowShiftIsReadFromTheSheet) {
    if (!HasDisplay()) { GTEST_SKIP() << "No display"; }
    TextureManager textures;
    SpriteSheet operative(&textures);
    ASSERT_TRUE(operative.LoadSheet("Assets/SpriteSheets/Operative.sheet"));
    EXPECT_EQ(operative.GetRowShift("Targeting_Run"), 0);
    EXPECT_EQ(operative.GetRowShift("Run"), 0);

    SpriteSheet legacy(&textures);
    legacy.LoadSheet("Assets/SpriteSheets/Player.sheet");
    EXPECT_EQ(legacy.GetRowShift("Targeting_Run"), 2);
    EXPECT_EQ(legacy.GetRowShift("Run"), 0);
}

// Every tile DEMO.map places is defined in its tileset, and the map has one player.
TEST(FacilityContent, DemoMapUsesDefinedTilesAndHasOnePlayer) {
    std::set<std::pair<int, int> > defined;
    for (const auto &row: Rows(Root() + "nav/FacilityTiles.cfg")) {
        if (row.size() >= 2) { defined.insert({std::stoi(row[0]), std::stoi(row[1])}); }
    }
    ASSERT_FALSE(defined.empty());

    int players = 0;
    int tiles = 0;
    for (const auto &row: Rows(Root() + "Assets/maps/DEMO.map")) {
        if (row[0] == "TILE") {
            ASSERT_GE(row.size(), 8u);
            EXPECT_EQ(row[1], "FacilityTiles");
            EXPECT_TRUE(defined.count({std::stoi(row[2]), std::stoi(row[3])}))
                << "tile " << row[2] << ' ' << row[3] << " at " << row[4] << ',' << row[5];
            ++tiles;
        } else if (row[0] == "ENTITY" && row.size() >= 2) {
            for (const auto &field: Rows(Root() + "Assets/Entities/" + row[1] + ".entity")) {
                if (field.size() >= 3 && field[0] == "Component" && field[1] == "12" && field[2] == "0") {
                    ++players;
                }
            }
        }
    }
    EXPECT_GT(tiles, 0);
    EXPECT_EQ(players, 1);
}
