#pragma once
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <functional>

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

    // Unit vector at i_angle radians (0 = right, positive = clockwise on screen).
    sf::Vector2f DirectionFromAngle(float i_angle);

    float AngleOf(sf::Vector2f i_direction);
}
