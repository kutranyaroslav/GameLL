#pragma once
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <functional>
#include <vector>

// Geometry for shots: where a bullet stops on the tile grid and on boxes.
namespace Ballistics {
    // Asks the map whether tile (x, y) blocks shots. On true, o_bounds holds the
    // solid part of the tile in tile-local coordinates (0..tileSize).
    using SolidTileQuery = std::function<bool(int i_x, int i_y, sf::FloatRect &o_bounds)>;

    struct Hit {
        bool m_hit = false;
        sf::Vector2f m_point;     // where the segment first touches the obstacle
        sf::Vector2f m_normal;    // axis-aligned surface normal at m_point
        float m_fraction = 1.f;   // 0 at the segment start, 1 at its end
    };

    // First intersection of the segment with an axis-aligned box. A start
    // point inside the box hits at the start.
    Hit SegmentVersusRect(sf::Vector2f i_start, sf::Vector2f i_end, const sf::FloatRect &i_rect);

    // Walks the tiles the segment crosses, nearest first, and returns the first
    // solid tile it touches. Tiles whose solid part is smaller than the tile are
    // only hit where that part is.
    Hit TraceTiles(sf::Vector2f i_start, sf::Vector2f i_end, float i_tileSize, const SolidTileQuery &i_query);

    // The outline of what a light at i_centre can reach within i_radius, for
    // i_arc radians around i_direction (2 pi for an all-round light). Rays go
    // out evenly (i_rays over a full circle) and also just past every solid tile
    // corner nearby, so shadow edges are sharp. Each point is where a ray stops,
    // pushed i_penetration into the obstacle so wall faces catch some light.
    // Points are in angle order from i_direction - i_arc / 2.
    std::vector<sf::Vector2f> LightOutline(sf::Vector2f i_centre, float i_radius, float i_tileSize,
                                           const SolidTileQuery &i_query, int i_rays = 96,
                                           float i_direction = 0.f, float i_arc = 6.2831853f,
                                           float i_penetration = 6.f);

    // Unit vector at i_angle radians (0 = right, positive = clockwise on screen).
    sf::Vector2f DirectionFromAngle(float i_angle);

    float AngleOf(sf::Vector2f i_direction);
}
