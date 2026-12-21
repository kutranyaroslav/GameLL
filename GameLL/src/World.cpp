#include "dev/Profiler.h"
#include "World.h"
#include <filesystem>
#include <array>
#include <fstream>
#include <set>
#include <sstream>

namespace {
    struct TilesetDefinition {
        const char *name;
        const char *config;
        const char *texture;
        bool gameplayDefault;
    };

    // Keep built-in tileset setup in one place. Add a catalog entry here when a
    // new tileset config and texture are added to nav/textures.cfg.
    constexpr std::array<TilesetDefinition, 26> BuiltInTilesets{
        {
            {"TestTileset", "Tiles.cfg", "Tilesheet", true},
            {"TestTileset2", "Tiles.cfg", "Tilesheet2", true},
            {"tileTest2", "Tiles.cfg", "Tilesheet", false},
            {"scifi_objects", "scifi_objects.cfg", "scifi_objects", true},
            {"scifi_objects2", "scifi_objects2.cfg", "scifi_objects2", false},
            {"scifi_tileset_01", "scifi_tileset_01.cfg", "scifi_tileset_01", false},
            {"scifi_tileset_02", "scifi_tileset_02.cfg", "scifi_tileset_02", false},
            {"BunkerObjects1", "BunkerObjects1.cfg", "BunkerObjects1", false},
            {"BunkerObjects2", "BunkerObjects2.cfg", "BunkerObjects2", false},
            {"BunkerObjects3Weapon", "BunkerObjects3Weapon.cfg", "BunkerObjects3Weapon", false},
            {"BunkerObjects4Flora", "BunkerObjects4Flora.cfg", "BunkerObjects4Flora", false},
            {"BunkerObjects4Flora2", "BunkerObjects4Flora2.cfg", "BunkerObjects4Flora2", false},
            {"BunkerTileset1", "BunkerTileset1.cfg", "BunkerTileset1", false},
            {"BunkerTileset2", "BunkerTileset2.cfg", "BunkerTileset2", false},
            {"BunkerTileset3", "BunkerTileset3.cfg", "BunkerTileset3", false},
            {"SpaceTilesetFloor", "SpaceTilesetFloor.cfg", "SpaceTilesetFloor", false},
            {"SpaceTilesetWalls", "SpaceTilesetWalls.cfg", "SpaceTilesetWalls", false},
            {"SpaceTilesetWalls2", "SpaceTilesetWalls2.cfg", "SpaceTilesetWalls2", false},
            {"Tile_A2-2", "Tile_A2-2.cfg", "Tile_A2-2", false},
            {"Tile_A2-3", "Tile_A2-3.cfg", "Tile_A2-3", false},
            {"tile-B-01", "tile-B-01.cfg", "tile-B-01", false},
            {"tile-B-02", "tile-B-02.cfg", "tile-B-02", false},
            {"tile-B-03", "tile-B-03.cfg", "tile-B-03", false},
            {"tile-B-04", "tile-B-04.cfg", "tile-B-04", false},
            {"tile-B-05", "tile-B-05.cfg", "tile-B-05", false},
            {"FacilityTiles", "FacilityTiles.cfg", "FacilityTiles", true}
        }
    };
}

World::World(SharedContext *i_context) : m_context(i_context), m_currentMap(nullptr) {
    std::string path = Utils::GetWorkingDirectory() + "Assets/maps/";
    std::error_code listError;
    for (const auto &entry: std::filesystem::directory_iterator(path, listError)) {
        if (entry.path().extension() == ".map") {
            AddMap(entry.path().stem().string());
        }
    }
}

World::~World() {
    Purge();
}

bool World::AddMap(const std::string &i_name, const std::string &i_tilesetName,
                   const std::string &i_tileset, const std::string &i_texture) {
    auto itr = m_maps.find(i_name);
    if (itr != m_maps.end() && !itr->second->HasTileset(i_tileset)) {
        AddTileset(i_name, i_tilesetName, i_tileset, i_texture);
        return false;
    }
    Map *map = new Map(m_context, i_name, i_tilesetName, i_tileset, i_texture);
    if (!map) { return false; }
    m_maps.emplace(i_name, map);
    return true;
}

bool World::RemoveMap(const std::string &i_name) {
    auto itr = m_maps.find(i_name);
    if (itr == m_maps.end()) { return false; }
    delete itr->second;
    m_maps.erase(itr);
    return true;
}

bool World::HasMap(const std::string &i_name) {
    return m_maps.find(i_name) != m_maps.end();
}

bool World::LoadMap(const std::string &i_name) {
    GAMELL_PROFILE_SCOPE("World::LoadMap");
    auto itr = m_maps.find(i_name);
    if (itr == m_maps.end()) { return false; }
    if (!itr->second) { return false; }
    // LoadNext purges the previous map first. LoadMap on its own appends to
    // whatever is already loaded, so entering a state that loads a map that is
    // already in memory added every ENTITY a second time.
    itr->second->LoadNext(i_name + ".map");
    m_currentMap = itr->second;
    return true;
}

//to do the logic for switching between the maps
bool World::SwitchTo(const std::string &i_name, const std::string &i_tileset, const std::string &i_texture) {
    GAMELL_PROFILE_SCOPE("World::SwitchTo");
    if (m_maps.empty()) { return false; }
    if (m_maps.find(i_name) == m_maps.end()) { return false; }
    if (!HasMap(i_name)) { return false; }
    if (GetCurrentMap()->GetMapName() == i_name) { return false; }
    // A map with no tilesets cannot load anything: Map::LoadMap returns
    // immediately on an empty tileset list. Bail out before committing, because
    // LoadNext purges the current map first and would otherwise leave the editor
    // with no tiles, no entities and nothing to paint with.
    Map *target = GetMap(i_name);
    if (!target || target->GetTilesets().empty()) { return false; }
    m_currentMap = target;
    target->LoadNext(i_name + ".map");
    return true;
}

bool World::AddTileset(const std::string &i_mapName, const std::string &i_tilesetName, const std::string &i_path,
                       const std::string &i_texture) {
    if (!HasMap(i_mapName)) { return false; }
    Map *map = GetMap(i_mapName);
    return map->AddTileset(i_tilesetName, i_path, i_texture);
}

bool World::AddConfiguredTilesets(const std::string &i_mapName, bool i_includeAll) {
    GAMELL_PROFILE_SCOPE("World::AddConfiguredTilesets");
    if (!HasMap(i_mapName)) { return false; }
    bool allAddedOrPresent = true;
    for (const TilesetDefinition &definition: BuiltInTilesets) {
        if (!i_includeAll && !definition.gameplayDefault) { continue; }
        if (HasTileset(i_mapName, definition.name)) { continue; }
        if (!AddTileset(i_mapName, definition.name, definition.config, definition.texture)) {
            allAddedOrPresent = false;
        }
    }
    return allAddedOrPresent;
}

namespace {
    // Whitespace-separated fields of each data line of a file ('|' lines are comments).
    std::vector<std::vector<std::string> > ReadRows(const std::string &i_file) {
        std::vector<std::vector<std::string> > rows;
        std::ifstream in(i_file);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '|') { continue; }
            std::istringstream fields(line);
            std::vector<std::string> row;
            std::string field;
            while (fields >> field) { row.push_back(field); }
            if (!row.empty()) { rows.push_back(std::move(row)); }
        }
        return rows;
    }

    std::set<std::string> TilesetsInMapFile(const std::string &i_mapName) {
        std::set<std::string> used;
        for (const auto &row: ReadRows(Utils::GetWorkingDirectory() + "Assets/maps/" + i_mapName + ".map")) {
            if (row.size() >= 2 && row[0] == "TILE") { used.insert(row[1]); }
        }
        return used;
    }
}

bool World::AddUsedTilesets(const std::string &i_mapName) {
    GAMELL_PROFILE_SCOPE("World::AddUsedTilesets");
    if (!HasMap(i_mapName)) { return false; }
    const std::set<std::string> used = TilesetsInMapFile(i_mapName);
    bool allAddedOrPresent = true;
    for (const TilesetDefinition &definition: BuiltInTilesets) {
        // The gameplay defaults stay: a map with no tilesets at all loads nothing.
        const bool wanted = used.count(definition.name) || definition.gameplayDefault;
        if (!wanted || HasTileset(i_mapName, definition.name)) { continue; }
        if (!AddTileset(i_mapName, definition.name, definition.config, definition.texture)) {
            allAddedOrPresent = false;
        }
    }
    return allAddedOrPresent;
}

std::vector<std::string> World::TexturesUsedBy(const std::string &i_mapName) const {
    GAMELL_PROFILE_SCOPE("World::TexturesUsedBy");
    const std::string root = Utils::GetWorkingDirectory();
    std::set<std::string> textures;
    const std::set<std::string> tilesets = TilesetsInMapFile(i_mapName);
    for (const TilesetDefinition &definition: BuiltInTilesets) {
        if (tilesets.count(definition.name) || definition.gameplayDefault) { textures.insert(definition.texture); }
    }
    std::set<std::string> entities;
    for (const auto &row: ReadRows(root + "Assets/maps/" + i_mapName + ".map")) {
        if (row.size() >= 2 && row[0] == "BACKGROUND") { textures.insert(row[1]); }
        if (row.size() >= 2 && row[0] == "ENTITY") { entities.insert(row[1]); }
    }
    entities.insert("PLAYER");
    for (const std::string &entity: entities) {
        for (const auto &row: ReadRows(root + "Assets/Entities/" + entity + ".entity")) {
            if (row.size() < 3 || row[0] != "Component" || row[1] != "1") { continue; }
            for (const auto &line: ReadRows(root + "Assets/SpriteSheets/" + row[2] + ".sheet")) {
                if (line.size() >= 3 && line[0] == "0") { textures.insert(line[2]); }   // state -> texture
                if (line.size() >= 2 && line[0] == "1") { textures.insert(line[1]); }   // sheet texture
            }
        }
    }
    return {textures.begin(), textures.end()};
}

bool World::RemoveTileset(const std::string &i_mapName, const std::string &i_tilesetName) {
    if (!HasMap(i_mapName)) { return false; }
    Map *map = GetMap(i_mapName);
    return map->RemoveTileset(i_tilesetName);
}

bool World::HasTileset(const std::string &i_mapName, const std::string &i_tilesetName) {
    if (!HasMap(i_mapName)) { return false; }
    Map *map = GetMap(i_mapName);
    return map->HasTileset(i_tilesetName);
}


Map *World::GetMap(const std::string &i_name) {
    auto itr = m_maps.find(i_name);
    if (itr == m_maps.end()) { return nullptr; }
    return itr->second;
}

Map *World::GetCurrentMap() { return m_currentMap; }

Maps &World::GetMaps() {
    return m_maps;
}

TileSet *World::GetTileset(const std::string &i_mapName, const std::string &i_tilesetName) {
    if (!HasMap(i_mapName)) { return nullptr; }
    Map *map = GetMap(i_mapName);
    return map->GetTileset(i_tilesetName);
}

void World::Purge() {
    GAMELL_PROFILE_SCOPE("World::Purge");
    for (auto &itr: m_maps) {
        delete itr.second;
        itr.second = nullptr;
    }
}


void World::Update(float i_dT) {
    GAMELL_PROFILE_SCOPE("World::Update");
    if (m_context->m_stateManager->GetCurrentState()->GetState() == StateType::Game ||
        m_context->m_stateManager->GetCurrentState()->GetState() == StateType::Developement) {
        if (m_currentMap) { m_currentMap->Update(i_dT); }
    }
}

// No state check here: the only callers are State_Game::Draw and the editor
// viewport, which already know they want the map. Testing the *current* state
// meant the map stopped drawing the moment anything was pushed on top of the
// game, so pausing emptied the room.
void World::Draw(sf::RenderTarget &i_target, const sf::View &i_view, unsigned int i_layer) {
    if (m_currentMap) { m_currentMap->Draw(i_target, i_view, i_layer); }
}
