#include "dev/Profiler.h"
#include "MapGenerator.h"
#include "Utilitites.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>
#include <tuple>
#include <vector>

namespace {
    // Tiles of nav/FacilityTiles.cfg: (column, row).
    struct TileId {
        int m_column;
        int m_row;
    };

    constexpr TileId SteelPlate{0, 0}, SteelPlateLight{1, 0}, Grate{2, 0}, Concrete{3, 0}, ConcreteCracked{4, 0},
            SmallTiles{5, 0}, Drain{6, 0}, Hazard{7, 0};
    constexpr TileId Decals[] = {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {6, 1}};
    constexpr TileId WallTop{0, 2}, WallTopEdge{1, 2};
    constexpr TileId WallFaces[] = {{2, 2}, {2, 2}, {3, 2}, {4, 2}, {2, 2}, {5, 2}, {6, 2}, {7, 2}};
    constexpr TileId Locker{0, 3}, Crate{1, 3}, Barrel{2, 3}, Terminal{3, 3}, AlarmTerminal{4, 3}, Desk{5, 3},
            Stretcher{6, 3}, Shelf{7, 3};

    constexpr int FloorLayer = 0, DecalLayer = 1, SolidLayer = 3, Elevation = 3, TileSize = 32;
    constexpr int MinLeaf = 11, MinRoom = 6, CorridorWidth = 3;

    struct Rect {
        int x, y, w, h;

        int CentreX() const { return x + w / 2; }
        int CentreY() const { return y + h / 2; }
    };

    enum class Kind { Ward, Office, Storage, Lockers };

    struct Room {
        Rect m_rect;
        Kind m_kind;
        TileId m_floor;
    };

    struct Cell {
        bool m_floor = false;
        TileId m_floorTile = Concrete;
        bool m_prop = false;
        TileId m_propTile{};
        bool m_decal = false;
        TileId m_decalTile{};
        int m_room = -1; // -1: corridor or wall
    };

    class Builder {
    public:
        Builder(std::uint32_t i_seed, int i_width, int i_height)
            : m_rng(i_seed), m_width(i_width), m_height(i_height), m_cells(i_width * i_height) {
        }

        MapGenerator::Result Build(const std::string &i_path) {
            Split({1, 1, m_width - 2, m_height - 2}, 0);
            if (m_rooms.size() < 2) { return {}; }
            DecorateRooms();
            Sprinkle();
            PlaceEntities();
            return Write(i_path);
        }

    private:
        std::mt19937 m_rng;
        int m_width, m_height;
        std::vector<Cell> m_cells;
        std::vector<Room> m_rooms;
        std::vector<std::tuple<std::string, int, int> > m_entities; // name, tile x, tile y
        int m_enemies = 0, m_pickups = 0;

        Cell &At(int x, int y) { return m_cells[y * m_width + x]; }

        bool IsFloor(int x, int y) const {
            return x >= 0 && y >= 0 && x < m_width && y < m_height && m_cells[y * m_width + x].m_floor;
        }

        int Random(int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(m_rng); }

        bool Chance(float p) { return std::uniform_real_distribution<float>(0.f, 1.f)(m_rng) < p; }

        // Splits the area in two until the pieces are small, puts a room in each piece and
        // joins the two halves with a corridor. Returns the index of a room inside the area.
        int Split(Rect i_area, int i_depth) {
            const bool canSplitX = i_area.w >= MinLeaf * 2;
            const bool canSplitY = i_area.h >= MinLeaf * 2;
            if ((!canSplitX && !canSplitY) || i_depth >= 5) { return MakeRoom(i_area); }
            const bool vertical = canSplitX && (!canSplitY || i_area.w > i_area.h || (i_area.w == i_area.h && Chance(0.5f)));
            Rect first = i_area, second = i_area;
            if (vertical) {
                const int at = Random(MinLeaf, i_area.w - MinLeaf);
                first.w = at;
                second.x += at;
                second.w -= at;
            } else {
                const int at = Random(MinLeaf, i_area.h - MinLeaf);
                first.h = at;
                second.y += at;
                second.h -= at;
            }
            const int a = Split(first, i_depth + 1);
            const int b = Split(second, i_depth + 1);
            Connect(m_rooms[a].m_rect, m_rooms[b].m_rect);
            return Chance(0.5f) ? a : b;
        }

        int MakeRoom(Rect i_leaf) {
            const int w = Random(MinRoom, std::max(MinRoom, i_leaf.w - 2));
            const int h = Random(MinRoom, std::max(MinRoom, i_leaf.h - 2));
            Rect room{i_leaf.x + Random(1, std::max(1, i_leaf.w - w - 1)), i_leaf.y + Random(1, std::max(1, i_leaf.h - h - 1)),
                      w, h};
            room.w = std::min(room.w, m_width - 1 - room.x);
            room.h = std::min(room.h, m_height - 1 - room.y);
            const Kind kinds[] = {Kind::Ward, Kind::Office, Kind::Storage, Kind::Lockers};
            const Kind kind = kinds[Random(0, 3)];
            const TileId floors[] = {SmallTiles, SteelPlate, Concrete, SteelPlateLight};
            const int index = static_cast<int>(m_rooms.size());
            m_rooms.push_back({room, kind, floors[static_cast<int>(kind)]});
            for (int y = room.y; y < room.y + room.h; ++y) {
                for (int x = room.x; x < room.x + room.w; ++x) {
                    Cell &cell = At(x, y);
                    cell.m_floor = true;
                    cell.m_room = index;
                    cell.m_floorTile = (kind == Kind::Storage && Chance(0.18f)) ? ConcreteCracked : floors[static_cast<int>(kind)];
                }
            }
            return index;
        }

        void CarveCorridor(int x, int y) {
            for (int dy = 0; dy < CorridorWidth; ++dy) {
                for (int dx = 0; dx < CorridorWidth; ++dx) {
                    const int cx = std::clamp(x + dx, 1, m_width - 2), cy = std::clamp(y + dy, 1, m_height - 2);
                    Cell &cell = At(cx, cy);
                    if (cell.m_floor) { continue; }
                    cell.m_floor = true;
                    cell.m_floorTile = Chance(0.06f) ? Drain : Concrete;
                }
            }
        }

        // An L-shaped corridor, CorridorWidth tiles wide, between two room centres.
        void Connect(const Rect &i_a, const Rect &i_b) {
            int x = i_a.CentreX() - 1, y = i_a.CentreY() - 1;
            const int tx = i_b.CentreX() - 1, ty = i_b.CentreY() - 1;
            const bool horizontalFirst = Chance(0.5f);
            for (int leg = 0; leg < 2; ++leg) {
                if ((leg == 0) == horizontalFirst) {
                    while (x != tx) {
                        CarveCorridor(x, y);
                        x += tx > x ? 1 : -1;
                    }
                } else {
                    while (y != ty) {
                        CarveCorridor(x, y);
                        y += ty > y ? 1 : -1;
                    }
                }
            }
            CarveCorridor(x, y);
        }

        // Props stand along a room's top and bottom rows, never in front of an opening.
        void DecorateRooms() {
            for (const Room &room: m_rooms) {
                const Rect &r = room.m_rect;
                for (int pass = 0; pass < 2; ++pass) {
                    const int y = pass == 0 ? r.y : r.y + r.h - 1;
                    const int outside = pass == 0 ? y - 1 : y + 1;
                    for (int x = r.x; x < r.x + r.w; ++x) {
                        if (IsFloor(x, outside) || IsFloor(x - 1, y) && At(x - 1, y).m_room != At(x, y).m_room ||
                            IsFloor(x + 1, y) && At(x + 1, y).m_room != At(x, y).m_room) { continue; }
                        if (x == r.x && IsFloor(x - 1, y)) { continue; }
                        if (x == r.x + r.w - 1 && IsFloor(x + 1, y)) { continue; }
                        if (!Chance(pass == 0 ? 0.45f : 0.25f)) { continue; }
                        Cell &cell = At(x, y);
                        cell.m_prop = true;
                        cell.m_propTile = PropFor(room.m_kind);
                    }
                }
            }
        }

        TileId PropFor(Kind i_kind) {
            switch (i_kind) {
                case Kind::Ward: return Chance(0.7f) ? Stretcher : Shelf;
                case Kind::Office: return Chance(0.5f) ? Desk : (Chance(0.6f) ? Terminal : AlarmTerminal);
                case Kind::Storage: return Chance(0.5f) ? Crate : (Chance(0.5f) ? Barrel : Shelf);
                case Kind::Lockers: return Chance(0.8f) ? Locker : Barrel;
            }
            return Crate;
        }

        void Sprinkle() {
            for (int y = 0; y < m_height; ++y) {
                for (int x = 0; x < m_width; ++x) {
                    Cell &cell = At(x, y);
                    if (!cell.m_floor || cell.m_prop || !Chance(0.06f)) { continue; }
                    cell.m_decal = true;
                    cell.m_decalTile = Decals[Random(0, static_cast<int>(std::size(Decals)) - 1)];
                }
            }
        }

        // A free floor cell of a room, away from props.
        bool FreeCell(const Room &i_room, int &o_x, int &o_y) {
            const Rect &r = i_room.m_rect;
            for (int tries = 0; tries < 40; ++tries) {
                const int x = Random(r.x + 1, r.x + r.w - 2), y = Random(r.y + 1, r.y + r.h - 2);
                const Cell &cell = At(x, y);
                bool taken = cell.m_prop;
                for (const auto &[name, ex, ey]: m_entities) { taken = taken || (std::abs(ex - x) < 2 && std::abs(ey - y) < 2); }
                if (!taken) {
                    o_x = x;
                    o_y = y;
                    return true;
                }
            }
            return false;
        }

        void PlaceEntities() {
            // The player starts in the first room; the Husk waits in the room farthest from it.
            const Room &start = m_rooms.front();
            m_entities.emplace_back("Operative", start.m_rect.CentreX(), start.m_rect.CentreY());
            std::size_t farthest = 1;
            float best = -1.f;
            for (std::size_t i = 1; i < m_rooms.size(); ++i) {
                const float d = std::hypot(float(m_rooms[i].m_rect.CentreX() - start.m_rect.CentreX()),
                                           float(m_rooms[i].m_rect.CentreY() - start.m_rect.CentreY()));
                if (d > best) {
                    best = d;
                    farthest = i;
                }
            }
            std::vector<std::string> loot = {"Shotgun", "SMG", "Shells", "Ammo9mm", "Grenade", "Grenade", "AidKit", "AidKit"};
            std::shuffle(loot.begin(), loot.end(), m_rng);
            std::size_t nextLoot = 0;
            int x, y;
            for (std::size_t i = 0; i < m_rooms.size(); ++i) {
                const Room &room = m_rooms[i];
                if (FreeCell(room, x, y)) { m_entities.emplace_back(Chance(0.7f) ? "FacilityLampRed" : "FacilityLampWhite", x, y); }
                if (i == 0) {
                    if (FreeCell(room, x, y)) {     // something to start with
                        m_entities.emplace_back("Grenade", x, y);
                        ++m_pickups;
                    }
                    continue;
                }
                const int enemies = i == farthest && m_rooms.size() >= 4 ? 1 : Random(1, 2);
                for (int e = 0; e < enemies; ++e) {
                    if (!FreeCell(room, x, y)) { break; }
                    m_entities.emplace_back(i == farthest && e == 0 && m_rooms.size() >= 4 ? "Husk" : "Corrupted", x, y);
                    ++m_enemies;
                }
                for (int p = 0; p < 2 && nextLoot < loot.size(); ++p) {
                    if (!FreeCell(room, x, y)) { break; }
                    m_entities.emplace_back(loot[nextLoot++], x, y);
                    ++m_pickups;
                }
            }
            // Whatever loot did not fit goes to random rooms.
            while (nextLoot < loot.size()) {
                const Room &room = m_rooms[Random(1, static_cast<int>(m_rooms.size()) - 1)];
                if (!FreeCell(room, x, y)) { break; }
                m_entities.emplace_back(loot[nextLoot++], x, y);
                ++m_pickups;
            }
        }

        MapGenerator::Result Write(const std::string &i_path) {
            std::ofstream out(i_path, std::ios::trunc);
            if (!out) { return {}; }
            out << "|type|-id|x|y|\n|Generated by MapGenerator (random facility). Re-generated on every new game.\n";
            out << "SIZE " << m_width << ' ' << m_height << "\nGRAVITY 0.2\nDEFAULT_FRICTION 0.1 0.1\n";
            out << "|ENTITY|Name|x|y|elevation\n";
            for (const auto &[name, x, y]: m_entities) {
                out << "ENTITY " << name << ' ' << x * TileSize + TileSize / 2 << ' ' << y * TileSize + TileSize / 2 << ' '
                        << Elevation << '\n';
            }
            out << "|TILE|tilesetname|id|row|x|y|layer|solid|\n";
            const auto tile = [&](TileId i_id, int x, int y, int i_layer, int i_solid) {
                out << "TILE FacilityTiles " << i_id.m_column << ' ' << i_id.m_row << ' ' << x << ' ' << y << ' ' << i_layer
                        << ' ' << i_solid << '\n';
            };
            // Sorted by layer, row, column: the order the game saves maps in.
            for (int y = 0; y < m_height; ++y) {
                for (int x = 0; x < m_width; ++x) {
                    const Cell &cell = At(x, y);
                    if (cell.m_floor) { tile(cell.m_floorTile, x, y, FloorLayer, 0); }
                }
            }
            for (int y = 0; y < m_height; ++y) {
                for (int x = 0; x < m_width; ++x) {
                    const Cell &cell = At(x, y);
                    if (cell.m_decal) { tile(cell.m_decalTile, x, y, DecalLayer, 0); }
                }
            }
            int faces = 0;
            for (int y = 0; y < m_height; ++y) {
                for (int x = 0; x < m_width; ++x) {
                    const Cell &cell = At(x, y);
                    if (cell.m_prop) {
                        tile(cell.m_propTile, x, y, SolidLayer, 1);
                    } else if (!cell.m_floor) {
                        if (IsFloor(x, y + 1)) {
                            tile(WallFaces[(x * 7 + y * 3 + faces++) % std::size(WallFaces)], x, y, SolidLayer, 1);
                        } else if (IsFloor(x, y - 1)) {
                            tile(WallTopEdge, x, y, SolidLayer, 1);
                        } else {
                            tile(WallTop, x, y, SolidLayer, 1);
                        }
                    }
                }
            }
            MapGenerator::Result result;
            result.m_ok = static_cast<bool>(out);
            result.m_rooms = static_cast<int>(m_rooms.size());
            result.m_enemies = m_enemies;
            result.m_pickups = m_pickups;
            return result;
        }
    };
}

MapGenerator::Result MapGenerator::Generate(std::uint32_t i_seed, const std::string &i_name, int i_width, int i_height) {
    GAMELL_PROFILE_SCOPE("MapGenerator::Generate");
    i_width = std::max(24, i_width);
    i_height = std::max(18, i_height);
    Builder builder(i_seed, i_width, i_height);
    return builder.Build(Utils::GetWorkingDirectory() + "Assets/maps/" + i_name + ".map");
}
