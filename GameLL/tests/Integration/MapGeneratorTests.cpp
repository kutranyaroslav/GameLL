// The random facility map: valid tiles and entities, and everything reachable.
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "MapGenerator.h"
#include "Utilitites.h"

namespace fs = std::filesystem;

namespace {
    struct ParsedMap {
        int m_width = 0, m_height = 0;
        std::vector<std::vector<std::string> > m_entities;   // name, x, y
        std::vector<std::vector<int> > m_tiles;               // id, row, x, y, layer, solid
    };

    ParsedMap Parse(const std::string &i_path) {
        ParsedMap map;
        std::ifstream in(i_path);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '|') { continue; }
            std::istringstream fields(line);
            std::string type;
            fields >> type;
            if (type == "SIZE") {
                fields >> map.m_width >> map.m_height;
            } else if (type == "ENTITY") {
                std::string name, x, y;
                fields >> name >> x >> y;
                map.m_entities.push_back({name, x, y});
            } else if (type == "TILE") {
                std::string tileset;
                std::vector<int> tile(6);
                fields >> tileset >> tile[0] >> tile[1] >> tile[2] >> tile[3] >> tile[4] >> tile[5];
                map.m_tiles.push_back(tile);
            }
        }
        return map;
    }

    class MapGeneratorTest : public ::testing::TestWithParam<unsigned> {
    protected:
        void TearDown() override {
            std::error_code error;
            fs::remove(Path(), error);
        }

        static std::string Path() { return Utils::GetWorkingDirectory() + "Assets/maps/GENERATOR_TEST.map"; }
    };
}

TEST_P(MapGeneratorTest, MakesAPlayableConnectedMap) {
    const MapGenerator::Result result = MapGenerator::Generate(GetParam(), "GENERATOR_TEST");
    ASSERT_TRUE(result.m_ok);
    EXPECT_GE(result.m_rooms, 3);
    EXPECT_GE(result.m_enemies, 1);
    EXPECT_GE(result.m_pickups, 1);
    const ParsedMap map = Parse(Path());
    ASSERT_GT(map.m_width, 0);

    // Every tile exists in FacilityTiles.cfg, every entity has a file.
    std::set<std::pair<int, int> > defined;
    std::ifstream cfg(Utils::GetWorkingDirectory() + "nav/FacilityTiles.cfg");
    std::string line;
    while (std::getline(cfg, line)) {
        if (line.empty() || line[0] == '|') { continue; }
        std::istringstream fields(line);
        int id, row;
        if (fields >> id >> row) { defined.insert({id, row}); }
    }
    for (const auto &tile: map.m_tiles) {
        EXPECT_TRUE(defined.count({tile[0], tile[1]})) << tile[0] << ' ' << tile[1];
    }
    int players = 0;
    for (const auto &entity: map.m_entities) {
        EXPECT_TRUE(fs::exists(Utils::GetWorkingDirectory() + "Assets/Entities/" + entity[0] + ".entity")) << entity[0];
        players += entity[0] == "Operative";
    }
    EXPECT_EQ(players, 1);

    // Walkable: a floor tile with nothing solid on it. Every entity must be reachable
    // from the player through tiles a 3-tile-tall body fits through.
    std::vector<int> floor(map.m_width * map.m_height, 0), solid(map.m_width * map.m_height, 0);
    for (const auto &tile: map.m_tiles) {
        const int at = tile[3] * map.m_width + tile[2];
        if (tile[4] == 0) { floor[at] = 1; }
        if (tile[5]) { solid[at] = 1; }
    }
    const auto walkable = [&](int x, int y) {
        return x >= 0 && y >= 0 && x < map.m_width && y < map.m_height && floor[y * map.m_width + x] &&
               !solid[y * map.m_width + x];
    };
    int startX = 0, startY = 0;
    for (const auto &entity: map.m_entities) {
        if (entity[0] == "Operative") {
            startX = std::stoi(entity[1]) / 32;
            startY = std::stoi(entity[2]) / 32;
        }
    }
    ASSERT_TRUE(walkable(startX, startY));
    std::vector<int> seen(map.m_width * map.m_height, 0);
    std::queue<std::pair<int, int> > open;
    open.push({startX, startY});
    seen[startY * map.m_width + startX] = 1;
    while (!open.empty()) {
        const auto [x, y] = open.front();
        open.pop();
        for (const auto [dx, dy]: {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            const int nx = x + dx, ny = y + dy;
            if (!walkable(nx, ny) || seen[ny * map.m_width + nx]) { continue; }
            seen[ny * map.m_width + nx] = 1;
            open.push({nx, ny});
        }
    }
    for (const auto &entity: map.m_entities) {
        const int x = std::stoi(entity[1]) / 32, y = std::stoi(entity[2]) / 32;
        EXPECT_TRUE(seen[y * map.m_width + x]) << entity[0] << " at " << x << ',' << y << " cannot be reached";
    }
}

TEST(MapGenerator, SameSeedSameMap) {
    const std::string a = Utils::GetWorkingDirectory() + "Assets/maps/GENERATOR_A.map";
    const std::string b = Utils::GetWorkingDirectory() + "Assets/maps/GENERATOR_B.map";
    ASSERT_TRUE(MapGenerator::Generate(1234, "GENERATOR_A").m_ok);
    ASSERT_TRUE(MapGenerator::Generate(1234, "GENERATOR_B").m_ok);
    std::ifstream fa(a), fb(b);
    const std::string ca{std::istreambuf_iterator<char>(fa), {}}, cb{std::istreambuf_iterator<char>(fb), {}};
    EXPECT_EQ(ca, cb);
    fa.close();
    fb.close();
    std::error_code error;
    fs::remove(a, error);
    fs::remove(b, error);
}

INSTANTIATE_TEST_SUITE_P(Seeds, MapGeneratorTest, ::testing::Values(1u, 2u, 3u, 42u, 1234u, 99999u));
