#pragma once
#include <cstdint>
#include <string>

// Builds a random facility map from the FacilityTiles set: rooms split from the map
// by binary space partitioning, joined by corridors three tiles wide (the player's
// collision box is three tiles tall), with floors, decals, props, lamps, enemies
// and pickups. Same seed, same map.
//
// The result is an ordinary .map file (Assets/maps/RANDOM.map by default), so the
// level editor can open and change it like any other map.
namespace MapGenerator {
    // Name of the map the main menu shows as "random"; starting it generates it again.
    constexpr const char *RandomMapName = "RANDOM";

    struct Result {
        bool m_ok = false;
        int m_rooms = 0;
        int m_enemies = 0;
        int m_pickups = 0;
    };

    // Writes Assets/maps/<i_name>.map. Width and height in tiles (at least 24 x 18).
    Result Generate(std::uint32_t i_seed, const std::string &i_name = RandomMapName, int i_width = 44,
                    int i_height = 32);
}
