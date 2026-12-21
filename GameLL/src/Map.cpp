#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "Map.h"
#include "C_Type.h"
#include "C_Interactable.h"
#include "Settings.h"
#include "S_Collision.h"
#include "S_Movement.h"
#include "S_Renderer.h"
#include "S_Interaction.h"
#include "C_SpriteSheet.h"
#include <cctype>
#include <iterator>
#include <algorithm>
#include <exception>
#include <iomanip>
#include <tuple>
#include <deque>
#include <sstream>
#include <vector>
#include <cmath>
#include <filesystem>

namespace {
    struct ConfigToken {
        std::string value;
        std::size_t begin;
        std::size_t end;
    };

    std::vector<ConfigToken> TokenizeConfigLine(const std::string &line) {
        std::vector<ConfigToken> tokens;
        std::size_t pos = 0;
        while (pos < line.size()) {
            while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) { ++pos; }
            if (pos == line.size()) { break; }
            const std::size_t begin = pos;
            while (pos < line.size() && !std::isspace(static_cast<unsigned char>(line[pos]))) { ++pos; }
            tokens.push_back({line.substr(begin, pos - begin), begin, pos});
        }
        return tokens;
    }

    bool ParseConfigFloat(const std::string &value, float &result) {
        try {
            std::size_t consumed = 0;
            result = std::stof(value, &consumed);
            return consumed == value.size() && std::isfinite(result);
        } catch (const std::exception &) { return false; }
    }

    bool ParseConfigFlag(const std::string &value, bool &result) {
        if (value == "0") {
            result = false;
            return true;
        }
        if (value == "1") {
            result = true;
            return true;
        }
        return false;
    }

    // Locate the friction/deadly/solid columns by their numeric shape. Tile names
    // are allowed to contain spaces, so they cannot be consumed as one token.
    bool FindTileConfigFields(const std::vector<ConfigToken> &tokens, std::size_t &propertyStart) {
        if (tokens.size() < 7) { return false; }
        for (std::size_t i = 2; i + 3 < tokens.size(); ++i) {
            float frictionX = 0.f, frictionY = 0.f;
            bool deadly = false, solid = false;
            if (ParseConfigFloat(tokens[i].value, frictionX) && frictionX >= 0.f && frictionX <= 1.f &&
                ParseConfigFloat(tokens[i + 1].value, frictionY) && frictionY >= 0.f && frictionY <= 1.f &&
                ParseConfigFlag(tokens[i + 2].value, deadly) && ParseConfigFlag(tokens[i + 3].value, solid)) {
                propertyStart = i;
                return true;
            }
        }
        return false;
    }
}

Map::Map(SharedContext *i_context, const std::string &i_mapName, const std::string &i_tilesetName
         , const std::string &i_tileset, const std::string &i_texture) : m_context(i_context), m_maxMapSize(32, 32),
                                                                         m_tileCount(0), m_tileSetCount(0),
                                                                         m_mapGravity(512.f), m_loadNextMap(false),
                                                                         m_defaultTile(i_context),
                                                                         m_tilesetName(i_tileset), m_texture(i_texture),
                                                                         m_mapName(i_mapName) {
    if (i_tileset != "" && i_texture != "" && i_tilesetName != "") {
        AddTileset(i_tilesetName, i_tileset, i_texture);
    }
}

Map::~Map() {
    // Smoke runs and tests must not change the maps in the repository.
    if (Settings::Get().IsSavingEnabled()) { SaveTiles(); }
    PurgeMap();
    PurgeTileSet();
}

bool Map::AddTileset(const std::string &i_name, const std::string &i_path, const std::string &i_texture) {
    auto itr = m_tilesets.find(i_name);
    if (itr != m_tilesets.end()) { return false; }
    TileSet tileset;
    if (!LoadTiles(i_name, i_path, i_texture, tileset)) { return false; }
    auto inserted = m_tilesets.emplace(i_name, std::move(tileset));
    if (!inserted.second) { return false; }
    m_tilesetPaths[i_name] = i_path;
    return true;
}

bool Map::RemoveTileset(const std::string &i_name) {
    ClearTileCache();
    auto itr = m_tilesets.find(i_name);
    if (itr == m_tilesets.end()) { return false; }
    for (auto &itr2: itr->second) {
        GAMELL_PROFILE_FREE(itr2.second);
        delete itr2.second;
    }
    itr->second.clear();
    m_tilesets.erase(itr);
    m_tilesetPaths.erase(i_name);
    return true;
}

bool Map::SaveTilesetHitbox(const std::string &i_name, const TileInfo *i_tile) {
    GAMELL_PROFILE_SCOPE("Map::SaveTilesetHitbox");
    if (!i_tile) { return false; }
    InvalidateShadows();
    auto source = m_tilesetPaths.find(i_name);
    if (source == m_tilesetPaths.end()) { return false; }
    const std::string fileName = Utils::GetWorkingDirectory() + "nav/" + source->second;
    std::ifstream input(fileName);
    if (!input.is_open()) { return false; }

    std::vector<std::string> lines;
    std::string line;
    bool updated = false;
    while (std::getline(input, line)) {
        const std::vector<ConfigToken> tokens = TokenizeConfigLine(line);
        if (!tokens.empty() && tokens[0].value[0] != '|') {
            try {
                const int tileId = std::stoi(tokens[0].value);
                const int tileRow = tokens.size() > 1 ? std::stoi(tokens[1].value) : -1;
                std::size_t propertyStart = 0;
                if (tileId == static_cast<int>(i_tile->m_id) &&
                    tileRow == static_cast<int>(i_tile->m_row) &&
                    FindTileConfigFields(tokens, propertyStart)) {
                    const std::size_t solidStart = tokens[propertyStart + 3].begin;
                    const std::size_t solidEnd = tokens[propertyStart + 3].end;
                    std::string suffix = line.substr(solidEnd);
                    const std::vector<ConfigToken> suffixTokens = TokenizeConfigLine(suffix);
                    std::size_t keepFrom = 0;
                    bool hasBounds = false;
                    if (!suffixTokens.empty() && ParseConfigFlag(suffixTokens[0].value, hasBounds)) {
                        keepFrom = suffixTokens[0].end;
                        if (hasBounds) {
                            if (suffixTokens.size() < 5) {
                                lines.push_back(line);
                                continue;
                            }
                            keepFrom = suffixTokens[4].end;
                        }
                    }
                    suffix = suffix.substr(keepFrom);
                    std::ostringstream collision;
                    collision << ' ' << (i_tile->m_hasCustomCollisionBounds ? 1 : 0);
                    if (i_tile->m_hasCustomCollisionBounds) {
                        collision << std::fixed << std::setprecision(3)
                                << ' ' << i_tile->m_collisionBounds.left
                                << ' ' << i_tile->m_collisionBounds.top
                                << ' ' << i_tile->m_collisionBounds.width
                                << ' ' << i_tile->m_collisionBounds.height;
                    }
                    line = line.substr(0, solidStart) + (i_tile->m_solid ? "1" : "0") +
                           collision.str() + suffix;
                    updated = true;
                }
            } catch (const std::exception &) {
                // Header/comment lines are copied unchanged.
            }
        }
        lines.push_back(line);
    }
    input.close();
    if (!updated) { return false; }

    std::ofstream output(fileName, std::ios::trunc);
    if (!output.is_open()) { return false; }
    for (const std::string &savedLine: lines) { output << savedLine << '\n'; }
    output.flush();
    const bool saved = output.good();
    output.close();
    return saved && !output.fail();
}

bool Map::HasTileset(const std::string &i_name) {
    return m_tilesets.find(i_name) != m_tilesets.end();
}

std::string Map::GetMapName() {
    return m_mapName;
}

TileSet *Map::GetTileset(const std::string &i_name) {
    auto found = m_tilesets.find(i_name);
    return found == m_tilesets.end() ? nullptr : &found->second;
}

TileMap *Map::GetTileMap() {
    return &m_tilemap;
}

std::vector<EntityPlacement> *Map::GetEntityPlacements() {
    return &m_entityPlacements;
}

void Map::SetTileShadow(TileInfo &tile, Lighting::Material material) {
    tile.m_shadow = std::move(material);
    InvalidateShadows();
}

void Map::SetShadowObject(const std::string &name, std::vector<Lighting::Shape> shapes) {
    if (shapes.empty()) { m_objects.erase(name); }
    else { m_objects[name] = std::move(shapes); }
    InvalidateShadows();
}

Lighting::Field &Map::ShadowField() {
    if (!m_shadowDirty) { return m_shadowField; }
    GAMELL_PROFILE_SCOPE("Shadows / Geometry Build");
    std::vector<Lighting::Shape> shapes;
    shapes.reserve(m_tilemap.size() / 4);
    for (const auto &placement : m_tilemap) {
        const auto *tile = placement.second;
        if (!tile || !tile->m_properties) { continue; }
        const auto &info = *tile->m_properties;
        // A linked door is represented once by the dynamic snapshot.
        if (tile->m_linkedEntity >= 0 && m_context && m_context->m_entityManager) {
            const auto *actor = m_context->m_entityManager->GetComponent<C_Interactable>(
                tile->m_linkedEntity, Component::Interactable);
            if (actor && actor->GetType() == InteractionType::Door) { continue; }
        }
        const auto cell = tile->m_cell;
        const auto owner = 1 + Lighting::Id(cell.y) * m_maxMapSize.x + cell.x;
        info.m_shadow.Append(shapes, sf::Vector2f(cell) * float(Sheet::Tile_Size),
                             info.m_solid, info.GetCollisionBounds(), owner);
    }
    Lighting::Id owner = Lighting::Id(1) << 62;
    for (const auto &object : m_objects) {
        for (auto shape : object.second) {
            shape.owner = owner;
            shapes.push_back(shape);
        }
        ++owner;
    }
    m_shadowField.ReplaceStatic(std::move(shapes));
    m_shadowDirty = false;
    return m_shadowField;
}

bool Map::SolidTileBounds(int i_x, int i_y, sf::FloatRect &o_bounds) {
    if (i_x < 0 || i_y < 0) { return false; }
    for (unsigned int layer = 0; layer < Sheet::Num_Layers; ++layer) {
        Tile *tile = GetTile(static_cast<unsigned int>(i_x), static_cast<unsigned int>(i_y), layer);
        if (!tile || !tile->m_properties || !tile->m_properties->m_solid) { continue; }
        o_bounds = tile->m_properties->GetCollisionBounds();
        return true;
    }
    return false;
}

//all coords given to the function must be divided by tile size
Tile *Map::GetTile(unsigned int i_x, unsigned int i_y, unsigned int i_layer) {
    if (i_x < 0 || i_y < 0 || i_x >= m_maxMapSize.x
        || i_y >= m_maxMapSize.y || i_layer < 0 || i_layer >= Sheet::Num_Layers
    ) {
        return nullptr;
    }

    auto itr = m_tilemap.find(ConvertCordinates(i_x, i_y, i_layer));
    //if (itr->second->m_properties->m_name == "EmptyBlock") { __debugbreak(); }
    return itr != m_tilemap.end() ? itr->second : nullptr;
}

const std::unordered_map<std::string, TileSet> &Map::GetTilesets() {
    return m_tilesets;
}

unsigned int Map::ConvertCordinates(const unsigned int &i_x, const unsigned int &i_y,
                                    const unsigned int &i_layer) const {
    return ((i_layer * m_maxMapSize.y + i_y) * m_maxMapSize.x + i_x);
}


void Map::Update(float i_dT) {
    sf::FloatRect viewSpace = m_context->m_wind->GetViewSpace();
    m_background.setPosition(viewSpace.left, viewSpace.top);
}

unsigned Map::OccupiedLayers(int x, int y) const {
    if (x < 0 || y < 0 || unsigned(x) >= m_maxMapSize.x || unsigned(y) >= m_maxMapSize.y) { return 0; }
    const auto found = m_occupied.find(ConvertCordinates(x,y,0));
    return found == m_occupied.end() ? 0u : found->second;
}

void Map::ClearTileCache() {
    m_chunks.clear();
    for (auto &visible : m_visible) { visible = {}; }
}

void Map::InvalidateTileVisual(unsigned x, unsigned y, unsigned layer) {
    if (layer >= Sheet::Num_Layers) { return; }
    const auto cx = x / ChunkSide, cy = y / ChunkSide;
    if (m_chunks.erase(ConvertCordinates(cx,cy,layer))) { GAMELL_PROFILE_COUNT(tileDirty, 1); }
    auto &visible = m_visible[layer];
    if (visible.range.contains(int(cx),int(cy))) { visible.dirty = true; }
}

void Map::Draw(sf::RenderTarget &target, const sf::View &view, unsigned layer) {
    GAMELL_PROFILE_SCOPE_VALUE("Rendering / tile layer", layer);
    if (layer >= Sheet::Num_Layers) { return; }
    auto &visible = m_visible[layer];
    {
        GAMELL_PROFILE_SCOPE("Map / collect visible tiles");
        const auto size = view.getSize();
        const float angle = view.getRotation() * .01745329252f;
        const float c = std::abs(std::cos(angle)), s = std::abs(std::sin(angle));
        sf::Vector2f half((c*size.x+s*size.y)/2,(s*size.x+c*size.y)/2);
        const auto lo = view.getCenter()-half, hi = view.getCenter()+half;
        constexpr float span = ChunkSide * Sheet::Tile_Size;
        const int x0 = std::max(0,int(std::floor(lo.x/span)));
        const int y0 = std::max(0,int(std::floor(lo.y/span)));
        const int x1 = std::min(int((m_maxMapSize.x+ChunkSide-1)/ChunkSide),int(std::ceil(hi.x/span)));
        const int y1 = std::min(int((m_maxMapSize.y+ChunkSide-1)/ChunkSide),int(std::ceil(hi.y/span)));
        if (x1 <= x0 || y1 <= y0) { return; }
        const sf::IntRect range(x0,y0,x1-x0,y1-y0);
        GAMELL_PROFILE_COUNT(chunks, range.width*range.height);
        if (visible.dirty || range != visible.range) {
            visible.geometry.Clear();
            visible.linked.clear();
            for (int cx=x0; cx<x1; ++cx) {
                for (int cy=y0; cy<y1; ++cy) {
                    const auto key = ConvertCordinates(cx,cy,layer);
                    auto [it, fresh] = m_chunks.try_emplace(key);
                    auto &chunk = it->second;
                    if (fresh) {
                        GAMELL_PROFILE_SCOPE("Map / rebuild tile chunk");
                        GAMELL_PROFILE_COUNT(rebuiltChunks, 1);
                        for (unsigned x=cx*ChunkSide; x<(cx+1)*ChunkSide; ++x) {
                            for (unsigned y=cy*ChunkSide; y<(cy+1)*ChunkSide; ++y) {
                                auto *tile = GetTile(x,y,layer);
                                if (!tile) { continue; }
                                if (tile->m_linkedEntity != -1) { chunk.linked.push_back(tile); continue; }
                                auto &sprite = tile->m_properties->m_sprite;
                                sprite.setPosition(float(x*Sheet::Tile_Size),float(y*Sheet::Tile_Size));
                                chunk.geometry.Add(sprite);
                            }
                        }
                    }
                    visible.geometry.Append(chunk.geometry);
                    visible.linked.insert(visible.linked.end(),chunk.linked.begin(),chunk.linked.end());
                }
            }
            visible.range = range;
            visible.dirty = false;
        }
    }
    // Linked doors/items may gain or lose an entity sprite without a map edit.
    for (const auto *tile : visible.linked) {
        auto *component = m_context->m_entityManager->GetComponent<C_SpriteSheet>(
            tile->m_linkedEntity,Component::SpriteSheet);
        if (component && component->GetSpriteSheet()) { continue; }
        auto &sprite = tile->m_properties->m_sprite;
        sprite.setPosition(sf::Vector2f(tile->m_cell)*float(Sheet::Tile_Size));
        m_dynamicTiles.Add(sprite);
    }
    if (visible.geometry.Empty() && visible.linked.empty()) { return; }
    GAMELL_PROFILE_GPU("GPU / Tile layer");
    visible.geometry.DrawCached(target);
    if (!visible.linked.empty()) { m_dynamicTiles.Draw(target); }
}

bool Map::PlaceEditorEntity(const std::string &name, sf::Vector2f position, unsigned layer, int *placedId) {
    GAMELL_PROFILE_SCOPE("Map::PlaceEditorEntity");
    if (m_mapFileName.empty() || layer >= Sheet::Num_Layers ||
        position.x < 0 || position.y < 0 || position.x >= m_maxMapSize.x * Sheet::Tile_Size ||
        position.y >= m_maxMapSize.y * Sheet::Tile_Size || (name == "PLAYER" && m_playerId >= 0)) {
        return false;
    }
    auto *entities = m_context->m_entityManager;
    const int id = entities->AddEntity(name);
    if (id < 0) { return false; }
    if (IsPlayerEntity(id) && m_playerId >= 0) {
        entities->RemoveEntity(id);
        return false;
    }
    auto *transform = entities->GetComponent<C_Position>(id, Component::Position);
    if (!transform) {
        entities->RemoveEntity(id);
        return false;
    }
    transform->SetPosition(position);
    transform->SetElevation(layer);
    if (IsPlayerEntity(id)) { m_playerId = id; }
    std::ostringstream record;
    record << std::setprecision(9) << "ENTITY " << name << ' ' << position.x << ' ' << position.y << ' ' << layer;
    m_entityPlacements.push_back({id, {}, record.str()});
    if (placedId) { *placedId = id; }
    return true;
}

EntityPlacement *Map::FindPlacement(int id) {
    if (id < 0) { return nullptr; }
    auto it = std::find_if(m_entityPlacements.begin(), m_entityPlacements.end(),
                           [id](const EntityPlacement &entry) { return entry.id == id; });
    return it == m_entityPlacements.end() ? nullptr : &*it;
}

namespace {
    constexpr float handleRadius = 6.f;

    sf::FloatRect HandleBounds(sf::Vector2f pos) {
        return {pos.x - handleRadius, pos.y - handleRadius, 2.f * handleRadius, 2.f * handleRadius};
    }

    bool SpritePixelHit(const sf::Sprite &sprite, sf::Vector2f position, sf::Vector2f point) {
        // The renderer may not have synchronized a freshly placed sprite yet.
        sf::Sprite placed = sprite;
        placed.setPosition(position);
        const auto local = placed.getInverseTransform().transformPoint(point);
        if (!placed.getLocalBounds().contains(local) || !placed.getTexture()) { return false; }
        const auto rect = placed.getTextureRect();
        const int x = rect.left + (rect.width < 0 ? -1 - int(local.x) : int(local.x));
        const int y = rect.top + (rect.height < 0 ? -1 - int(local.y) : int(local.y));
        const auto size = placed.getTexture()->getSize();
        if (x < 0 || y < 0 || unsigned(x) >= size.x || unsigned(y) >= size.y) { return false; }
        return placed.getTexture()->copyToImage().getPixel(x, y).a != 0;
    }
}

int Map::PickEditorEntity(sf::Vector2f point, unsigned layer, sf::Vector2f &grabOffset) const {
    int best = -1;
    std::tuple<bool, bool, unsigned, float, int> bestRank{};
    for (const auto &entry: m_entityPlacements) {
        if (entry.id < 0) { continue; }
        auto *transform = m_context->m_entityManager->GetComponent<C_Position>(entry.id, Component::Position);
        if (!transform) { continue; }
        const auto pos = transform->GetPosition();
        const bool handle = HandleBounds(pos).contains(point);
        const auto elevation = transform->getElevation();
        // Handles are explicit click targets. For overlapping sprites prefer the
        // active layer, then the highest visible layer and the frontmost actor.
        const auto rank = std::make_tuple(handle, elevation == layer, elevation, pos.y, entry.id);
        if (best >= 0 && rank <= bestRank) { continue; }
        if (!handle) {
            auto *component = m_context->m_entityManager->GetComponent<C_SpriteSheet>(entry.id, Component::SpriteSheet);
            if (!component || !component->GetSpriteSheet() ||
                !SpritePixelHit(*component->GetSpriteSheet()->GetSprite(), pos, point)) { continue; }
        }
        best = entry.id;
        bestRank = rank;
        grabOffset = pos - point;
    }
    return best;
}

void Map::DrawEntityHandles(sf::RenderTarget &target, unsigned layer, int selected) const {
    GAMELL_PROFILE_SCOPE("Map::DrawEntityHandles");
    sf::RectangleShape handle({2.f * handleRadius, 2.f * handleRadius});
    handle.setOutlineThickness(1.5f);
    handle.setFillColor({24, 29, 38, 155});
    for (const auto &entry: m_entityPlacements) {
        if (entry.id < 0) { continue; }
        auto *transform = m_context->m_entityManager->GetComponent<C_Position>(entry.id, Component::Position);
        if (!transform) { continue; }
        handle.setPosition(HandleBounds(transform->GetPosition()).getPosition());
        const auto color = transform->getElevation() == layer ? sf::Color(139, 207, 245) : sf::Color(158, 163, 176);
        handle.setOutlineColor(entry.id == selected ? sf::Color::Yellow : color);
        target.draw(handle);
    }
}

bool Map::MoveEditorEntity(int id, sf::Vector2f position) {
    auto *entry = FindPlacement(id);
    if (!entry || position.x < 0 || position.y < 0 || position.x >= m_maxMapSize.x * Sheet::Tile_Size ||
        position.y >= m_maxMapSize.y * Sheet::Tile_Size) { return false; }
    auto *entities = m_context->m_entityManager;
    auto *transform = entities->GetComponent<C_Position>(id, Component::Position);
    if (!transform || position == transform->GetPosition()) { return false; }
    transform->SetPosition(position);
    if (auto *sprite = entities->GetComponent<C_SpriteSheet>(id, Component::SpriteSheet)) {
        if (sprite->GetSpriteSheet()) { sprite->UpdatePosition(position); }
    }
    if (auto *collider = entities->GetComponent<C_Collidable>(id, Component::Collidable)) {
        collider->SetPosition(position);
    }
    if (auto *renderer = m_context->m_systemManager->GetSystem<S_Renderer>(System::Renderer)) {
        renderer->SortDrawables();
    }
    const auto tokens = TokenizeConfigLine(entry->row);
    std::ostringstream coords;
    coords << std::setprecision(9) << position.x << ' ' << position.y;
    if (tokens.size() >= 4) {
        entry->row.replace(tokens[2].begin, tokens[3].end - tokens[2].begin, coords.str());
    } else {
        entry->row = "ENTITY " + entities->GetEntityName(id) + ' ' + coords.str() + ' ' + std::to_string(
                         transform->getElevation());
    }
    return true;
}

bool Map::RemoveEditorEntity(int id) {
    GAMELL_PROFILE_SCOPE("Map::RemoveEditorEntity");
    auto *entry = FindPlacement(id);
    if (!entry || !m_context->m_entityManager->RemoveEntity(id)) { return false; }
    entry->id = -1;
    entry->row.clear();
    if (m_playerId == id) { m_playerId = -1; }
    return true;
}

bool Map::SaveTiles() {
    GAMELL_PROFILE_SCOPE("Map::SaveTiles");
    if (m_mapFileName.empty()) { return false; }
    //saving of the header lines of the .map file 
    std::vector<std::string> headerLines;

    std::ifstream file(m_mapFileName);
    if (!file.is_open()) { return false; }

    std::string line;
    bool hasSizeHeader = false;
    bool reachedTiles = false;
    // Identical rows are distinct placements. Match them in their original order.
    std::unordered_map<std::string, std::deque<const EntityPlacement *> > saved;
    for (const auto &entry: m_entityPlacements) {
        if (!entry.savedRow.empty()) { saved[entry.savedRow].push_back(&entry); }
    }

    while (std::getline(file, line)) {
        std::stringstream stream(line);

        std::string type;
        stream >> type;
        if (type == "SIZE") { hasSizeHeader = true; }

        if (type == "TILE") { reachedTiles = true; }
        if (type == "SHADOW" && reachedTiles) { headerLines.push_back(line); continue; }
        if (type == "ENTITY") {
            auto found = saved.find(line);
            if (found != saved.end() && !found->second.empty()) {
                const auto *entry = found->second.front();
                found->second.pop_front();
                if (!entry->row.empty()) { headerLines.push_back(entry->row); }
            } else { headerLines.push_back(line); }
        } else if (!reachedTiles) { headerLines.push_back(line); }
    }

    if (file.bad()) { return false; }
    for (const auto &group: saved) {
        for (const auto *entry: group.second) {
            if (entry->row != entry->savedRow) {
                std::cerr << "Map entity changed on disk during editing: " << entry->savedRow << '\n';
                return false;
            }
        }
    }
    file.close();
    // An unreadable, empty, or malformed source must never be replaced by a
    // headerless map. Keep the original intact so it can be repaired manually.
    if (!hasSizeHeader || headerLines.empty()) { return false; }

    // Build the new file first. Tiles go out sorted by layer, row and column, so the
    // file only changes where the map did, and a map that was not edited is not
    // rewritten at all (the map saves itself whenever it is destroyed).
    std::ostringstream content;
    for (const std::string &line: headerLines) {
        content << line << '\n';
    }
    for (const auto &entry: m_entityPlacements) {
        if (entry.savedRow.empty() && !entry.row.empty()) { content << entry.row << '\n'; }
    }
    // Tiles from tilesets this machine could not load are written back as they were.
    std::vector<std::tuple<unsigned int, unsigned int, unsigned int, std::string> > tiles;
    tiles.reserve(m_tilemap.size() + m_unloadedTiles.size());
    for (auto const &pair: m_tilemap) {
        const unsigned int key = pair.first;
        const Tile *tile = pair.second;
        //decoding of the key
        const unsigned int x = key % m_maxMapSize.x;
        const unsigned int temp = key / m_maxMapSize.x;
        const unsigned int y = temp % m_maxMapSize.y;
        const unsigned int layer = temp / m_maxMapSize.y;
        std::ostringstream line;
        line << "TILE "
                << tile->m_properties->m_tilesetName << ' '
                << tile->m_properties->m_id << ' '
                << tile->m_properties->m_row << ' '
                << x << ' '
                << y << ' '
                << layer << ' '
                << tile->m_properties->m_solid;
        if (tile->m_checkout) {
            line << " CHECKOUT " << tile->m_checkoutMap;
        }
        tiles.emplace_back(layer, y, x, line.str());
    }
    for (const std::string &line: m_unloadedTiles) {
        std::istringstream fields(line);
        std::string type, tileset;
        int id = 0, row = 0;
        unsigned int x = 0, y = 0, layer = 0;
        fields >> type >> tileset >> id >> row >> x >> y >> layer;
        tiles.emplace_back(layer, y, x, line);
    }
    std::sort(tiles.begin(), tiles.end());
    for (const auto &tile: tiles) {
        content << std::get<3>(tile) << '\n';
    }
    const auto markSaved = [this]() {
        m_entityPlacements.erase(std::remove_if(m_entityPlacements.begin(), m_entityPlacements.end(),
                                                [](const EntityPlacement &entry) { return entry.row.empty(); }),
                                 m_entityPlacements.end());
        for (auto &entry: m_entityPlacements) { entry.savedRow = entry.row; }
    };
    {
        std::ifstream current(m_mapFileName, std::ios::binary);
        std::string existing{std::istreambuf_iterator<char>(current), {}};
        existing.erase(std::remove(existing.begin(), existing.end(), '\r'), existing.end());
        if (current.good() || current.eof()) {
            // Same lines, maybe in another order (maps saved by older versions): the
            // map was not edited, so leave the file as it is.
            const auto sortedLines = [](const std::string &i_text) {
                std::vector<std::string> lines;
                std::istringstream stream(i_text);
                std::string line;
                while (std::getline(stream, line)) {
                    while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) { line.pop_back(); }
                    if (!line.empty()) { lines.push_back(line); }
                }
                std::sort(lines.begin(), lines.end());
                return lines;
            };
            if (existing == content.str() || sortedLines(existing) == sortedLines(content.str())) {
                markSaved();
                return true;
            }
        }
    }

    std::error_code backupError;
    std::filesystem::path backupPath(m_mapFileName);
    backupPath += ".bak";
    if (!std::filesystem::copy_file(m_mapFileName, backupPath,
                                    std::filesystem::copy_options::overwrite_existing, backupError) || backupError) {
        std::cerr << "Could not create map backup '" << backupPath.string()
                << "': " << backupError.message() << '\n';
        return false;
    }

    const std::filesystem::path staging = m_mapFileName + ".saving";
    std::ofstream outFile(staging, std::ios::trunc);
    if (!outFile.is_open())
        return false;
    outFile << content.str();
    outFile.close();
    std::error_code error;
    if (outFile.good()) {
        std::filesystem::rename(staging, m_mapFileName, error);
        if (!error) {
            markSaved();
            return true;
        }
    }
    std::filesystem::remove(staging, error);
    return false;
}


void Map::PurgeMap() {
    GAMELL_PROFILE_SCOPE("Map::PurgeMap");
    m_shadowField.Clear();
    ClearTileCache();
    m_occupied.clear();
    m_objects.clear();
    InvalidateShadows();
    m_entityPlacements.clear();
    m_tileCount = 0;
    for (auto &itr: m_tilemap) {
        GAMELL_PROFILE_FREE(itr.second);
        delete itr.second;
    }
    m_tilemap.clear();
    m_context->m_entityManager->Purge();
    // Purge() destroyed the player entity, so the cached id no longer refers
    // to anything.
    m_playerId = -1;
    if (m_backgroundTexture == "") { return; }
    m_context->m_textureManager->ReleaseResource(m_backgroundTexture);
    m_backgroundTexture = "";
}

void Map::PurgeTileSet() {
    ClearTileCache();
    GAMELL_PROFILE_SCOPE("Map::PurgeTileSet");
    for (auto &itr: m_tilesets) {
        TileSet &itr2 = itr.second;
        for (auto &tilepair: itr2) {
            GAMELL_PROFILE_FREE(tilepair.second);
            delete tilepair.second;
        }
        itr2.clear();
    }
    m_tilesets.clear();
    m_tilesetPaths.clear();
    m_tileSetCount = 0;
}

bool Map::LoadTiles(const std::string &i_name, const std::string &i_path, const std::string &i_texture,
                    TileSet &i_outTiles) {
    GAMELL_PROFILE_SCOPE_TEXT("Map / load tileset", i_path);
    std::ifstream file;
    file.open(Utils::GetWorkingDirectory() + "nav/" + i_path);
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            const std::vector<ConfigToken> tokens = TokenizeConfigLine(line);
            if (tokens.empty() || tokens[0].value[0] == '|') { continue; }
            int tileId = -1, tileRow = -1;
            try {
                tileId = std::stoi(tokens[0].value);
                tileRow = tokens.size() > 1 ? std::stoi(tokens[1].value) : -1;
            } catch (const std::exception &) { continue; }
            std::size_t propertyStart = 0;
            if (tileId < 0 || tileRow < 0 || !FindTileConfigFields(tokens, propertyStart)) { continue; }
            TileKey key{tileId, tileRow};
            ///Add texture of tile set by name Tilesheet in textures.cfg 
            TileInfo *tile = new TileInfo(m_context, i_texture, tileId, tileRow);
            GAMELL_PROFILE_ALLOC(tile, sizeof(*tile));
            // Без этого SaveTiles писал пустое имя тайлсета в строку TILE ("TILE  0 0 15 5 0 0"),
            // а LoadMap такие строки молча пропускал - карта пустела от сессии к сессии.
            tile->m_tilesetName = i_name;
            for (std::size_t nameToken = 2; nameToken < propertyStart; ++nameToken) {
                if (!tile->m_name.empty()) { tile->m_name += ' '; }
                tile->m_name += tokens[nameToken].value;
            }
            ParseConfigFloat(tokens[propertyStart].value, tile->m_friction.x);
            ParseConfigFloat(tokens[propertyStart + 1].value, tile->m_friction.y);
            ParseConfigFlag(tokens[propertyStart + 2].value, tile->m_deadly);
            ParseConfigFlag(tokens[propertyStart + 3].value, tile->m_solid);
            if (!tile->m_shadow.Parse(line.substr(tokens[propertyStart + 3].end))) {
                std::cerr << "Invalid Shadow suffix in " << i_name << " tile " << tileId << ',' << tileRow << '\n';
            }

            std::stringstream tail(line.substr(tokens[propertyStart + 3].end));
            std::string firstTailToken;
            std::string material;
            bool customAabb = false;
            if (tail >> firstTailToken) {
                bool hasAabbFlag = false;
                if (ParseConfigFlag(firstTailToken, hasAabbFlag)) {
                    customAabb = hasAabbFlag;
                    if (customAabb) {
                        float left = 0.f, top = 0.f, width = 0.f, height = 0.f;
                        if (tail >> left >> top >> width >> height) {
                            tile->m_hasCustomCollisionBounds = true;
                            tile->m_collisionBounds = sf::FloatRect(left, top, width, height);
                        }
                    }
                    tail >> material;
                } else {
                    material = firstTailToken;
                }
            }
            if (material != "") {
                int numofMaterialTags = 0;
                tail >> numofMaterialTags;
                for (int i = 0; i < numofMaterialTags; ++i) {
                    std::string materialTag;
                    //a count bigger than the tags on the line used to tag the tile with None
                    if (!(tail >> materialTag)) { break; }
                    Materials::MaterialType type = Materials::StringToMaterialType(materialTag);
                    if (type == Materials::MaterialType::None) { continue; }
                    tile->m_materialTags.push_back(type);
                }
            }

            if (!i_outTiles.emplace(key, tile).second) {
                std::cout << "Dublicate file \n " << std::endl;
                GAMELL_PROFILE_FREE(tile);
                delete tile;
            }
        }
        file.close();
        return true;
    } else {
        return false;
    }
}

bool Map::IsPlayerEntity(int i_id) const {
    auto *type = m_context->m_entityManager->GetComponent<C_Type>(i_id, Component::Type);
    return type && type->GetType() == EntityType::Player;
}

void Map::LoadMap(const std::string &i_path) {
    GAMELL_PROFILE_SCOPE_TEXT("Map / load map", i_path);
    if (m_tilesets.empty()) { return; }
    std::ifstream file;
    file.open(Utils::GetWorkingDirectory() + "Assets/maps/" + i_path);
    m_mapFileName = Utils::GetWorkingDirectory() + "Assets/maps/" + i_path;
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            if (line[0] == '|') { continue; }
            std::stringstream keystream(line);
            std::string type;
            keystream >> type;
            if (type == "SHADOW") {
                std::string name;
                Lighting::Shape shape;
                auto &r = shape.bounds;
                if (keystream >> name >> r.left >> r.top >> r.width >> r.height >> shape.transmission &&
                    r.width > 0 && r.height > 0 && shape.transmission >= 0 && shape.transmission <= 1) {
                    m_objects[name].push_back(shape);
                    InvalidateShadows();
                } else {
                    std::cerr << "Invalid SHADOW row in " << i_path << '\n';
                }
            } else if (type == "TILE") {
                int tileId = 0;
                int row = 0;
                std::string tilesetname;
                keystream >> tilesetname;
                keystream >> tileId;
                keystream >> row;
                if (tileId < 0) { continue; }
                TileKey key{tileId, row};
                auto itr = m_tilesets.find(tilesetname);
                if (itr == m_tilesets.end()) {
                    // A tileset this machine does not have (its config or art is missing):
                    // keep the line so saving the map does not delete those tiles.
                    m_unloadedTiles.push_back(line.back() == '\r' ? line.substr(0, line.size() - 1) : line);
                    continue;
                }
                TileSet &itr2 = itr->second;
                auto itr3 = itr2.find(key);
                if (itr3 == itr2.end()) {
                    m_unloadedTiles.push_back(line.back() == '\r' ? line.substr(0, line.size() - 1) : line);
                    continue;
                }
                sf::Vector2i tileCords;
                unsigned int tileLayer;
                unsigned int tileSolidity;
                keystream >> tileCords.x >> tileCords.y >> tileLayer >> tileSolidity;
                if (tileCords.x > m_maxMapSize.x || tileCords.y > m_maxMapSize.y || tileLayer >= Sheet::Num_Layers) {
                    continue;
                }
                Tile *tile = PlaceTile(tileCords.x, tileCords.y, tileLayer, itr3->second);
                std::string warp;
                keystream >> warp;
                tile->m_checkout = false;
                if (warp == "CHECKOUT") {
                    std::string nextmap;
                    keystream >> nextmap;
                    tile->m_checkout = true;
                    tile->m_checkoutMap = nextmap;
                    m_checkoutTiles.emplace(std::make_pair(nextmap, tile));
                }
            } else if (type == "BACKGROUND") {
                if (m_backgroundTexture != "") { continue; }
                keystream >> m_backgroundTexture;
                if (!m_context->m_textureManager->RequireResource(m_backgroundTexture)) {
                    m_backgroundTexture = "";
                    continue;
                }
                sf::Texture *texture = m_context->m_textureManager->GetResource(m_backgroundTexture);
                m_background.setTexture(*texture);
                sf::Vector2f viewSize = m_context->m_stateManager->GetCurrentState()->GetView()->getSize();
                sf::Vector2u TextureSize = texture->getSize();
                sf::Vector2f scaleFactors;
                scaleFactors.x = viewSize.x / TextureSize.x;
                scaleFactors.y = viewSize.y / TextureSize.y;
                m_background.setScale(scaleFactors);
            } else if (type == "SIZE") {
                keystream >> m_maxMapSize.x >> m_maxMapSize.y;
            } else if (type == "GRAVITY") {
                keystream >> m_mapGravity;
            } else if (type == "DEFAULT_FRICTION") {
                keystream >> m_defaultTile.m_friction.x >> m_defaultTile.m_friction.y;
            } else if (type == "ENTITY") {
                m_entityPlacements.push_back({-1, line, line});
                std::string name;
                keystream >> name;
                if (name == "PLAYER" && m_playerId != -1) {
                    continue;
                }
                int entityId = m_context->m_entityManager->AddEntity(name);
                if (entityId < 0) { continue; }
                if (IsPlayerEntity(entityId)) {
                    // Only one player per map, whatever its entity file is called.
                    if (m_playerId != -1) {
                        m_context->m_entityManager->RemoveEntity(entityId);
                        m_entityPlacements.back().id = -1;
                        continue;
                    }
                    m_playerId = entityId;
                }
                C_Base *position = m_context->m_entityManager->GetComponent<C_Position>(entityId, Component::Position);
                if (position) {
                    keystream >> *position;
                    m_entityPlacements.back().id = entityId;
                }
            }
        }

        m_context->m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Movement>(System::Movement)->
                SetMap(this);
        m_context->m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Collision>(System::Collision)->
                SetMap(this);
        file.close();
    }
}

void Map::LoadNext(const std::string &i_name) {
    GAMELL_PROFILE_SCOPE("Map::LoadNext");
    PurgeMap();
    m_unloadedTiles.clear();
    m_checkoutTiles.clear();
    LoadMap(i_name);
}

Tile *Map::PlaceTile(unsigned int i_x, unsigned int i_y, unsigned int i_layer, TileInfo *i_info) {
    if (!i_info) { return nullptr; }
    RemoveTile(i_x, i_y, i_layer); // если там уже что-то стояло — уберём вместе с его сущностью

    Tile *tile = new Tile();
    GAMELL_PROFILE_ALLOC(tile, sizeof(*tile));
    tile->m_properties = i_info;
    tile->m_cell = {i_x, i_y};
    InvalidateShadows();
    tile->m_checkout = false;

    for (auto &tag: i_info->m_materialTags) {
        int linked = m_context->m_systemManager->GetSystem<S_Interaction>(System::Interaction)
                ->SpawnForTile(tag,
                               sf::Vector2f((i_x + 0.5f) * Sheet::Tile_Size, (i_y + 0.5f) * Sheet::Tile_Size),
                               i_layer);
        if (linked != -1) {
            //means entity is spawned
            tile->m_linkedEntity = linked;
            break;
        }
    }

    m_tilemap.emplace(ConvertCordinates(i_x, i_y, i_layer), tile);
    InvalidateTileVisual(i_x,i_y,i_layer);
    if (i_layer < Sheet::Num_Layers) { m_occupied[ConvertCordinates(i_x,i_y,0)] |= 1u << i_layer; }
    return tile;
}

bool Map::RemoveTile(unsigned int i_x, unsigned int i_y, unsigned int i_layer) {
    auto itr = m_tilemap.find(ConvertCordinates(i_x, i_y, i_layer));
    if (itr == m_tilemap.end()) { return false; }
    if (itr->second->m_linkedEntity != -1) {
        // иначе перекраска клетки в редакторе оставляет старую аптечку висеть без тайла под ней
        m_context->m_entityManager->RemoveEntity(itr->second->m_linkedEntity);
    }
    GAMELL_PROFILE_FREE(itr->second);
    delete itr->second;
    InvalidateTileVisual(i_x,i_y,i_layer);
    const auto cell = m_occupied.find(ConvertCordinates(i_x,i_y,0));
    if (cell != m_occupied.end() && i_layer < Sheet::Num_Layers) {
        cell->second &= ~(1u << i_layer);
        if (!cell->second) { m_occupied.erase(cell); }
    }
    m_tilemap.erase(itr);
    InvalidateShadows();
    return true;
}


float Map::GetGravity() const { return m_mapGravity; }

TileInfo *Map::GetDefaultTile() { return &m_defaultTile; }
unsigned int Map::GetTileSize() const { return Sheet::Tile_Size; }
const sf::Vector2u &Map::GetMapSize() const { return m_maxMapSize; }
const sf::Vector2f &Map::GetPlayerStart() const { return m_playerStart; }

void Map::SetMapName(const std::string &i_name) {
    m_mapName = i_name;
}

void Map::SetTileSet(const std::string &i_tileset) {
    m_tilesetName = i_tileset;
}

void Map::SetTexture(const std::string &i_texture) {
    m_texture = i_texture;
}

int Map::GetPlayerId() { return m_playerId; }
