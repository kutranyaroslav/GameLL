#include "Ballistics.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Ballistics {
    Hit SegmentVersusRect(sf::Vector2f i_start, sf::Vector2f i_end, const sf::FloatRect &i_rect) {
        Hit result;
        if (i_rect.width <= 0.f || i_rect.height <= 0.f) { return result; }
        const sf::Vector2f delta = i_end - i_start;
        float enter = 0.f, exit = 1.f;
        sf::Vector2f normal(0.f, 0.f);
        const float mins[2] = {i_rect.left, i_rect.top};
        const float maxs[2] = {i_rect.left + i_rect.width, i_rect.top + i_rect.height};
        const float origin[2] = {i_start.x, i_start.y};
        const float move[2] = {delta.x, delta.y};
        for (int axis = 0; axis < 2; ++axis) {
            if (move[axis] == 0.f) {
                if (origin[axis] < mins[axis] || origin[axis] > maxs[axis]) { return result; }
                continue;
            }
            float nearT = (mins[axis] - origin[axis]) / move[axis];
            float farT = (maxs[axis] - origin[axis]) / move[axis];
            float sign = -1.f; // entering through the min face points the normal backwards
            if (nearT > farT) {
                std::swap(nearT, farT);
                sign = 1.f;
            }
            if (nearT > enter) {
                enter = nearT;
                normal = axis == 0 ? sf::Vector2f(sign, 0.f) : sf::Vector2f(0.f, sign);
            }
            exit = std::min(exit, farT);
            if (enter > exit) { return result; }
        }
        result.m_hit = true;
        result.m_fraction = enter;
        result.m_point = i_start + delta * enter;
        result.m_normal = normal;
        return result;
    }

    Hit TraceTiles(sf::Vector2f i_start, sf::Vector2f i_end, float i_tileSize, const SolidTileQuery &i_query) {
        Hit none;
        if (i_tileSize <= 0.f || !i_query) { return none; }
        const sf::Vector2f delta = i_end - i_start;
        int x = static_cast<int>(std::floor(i_start.x / i_tileSize));
        int y = static_cast<int>(std::floor(i_start.y / i_tileSize));
        const int endX = static_cast<int>(std::floor(i_end.x / i_tileSize));
        const int endY = static_cast<int>(std::floor(i_end.y / i_tileSize));
        const int stepX = delta.x > 0.f ? 1 : (delta.x < 0.f ? -1 : 0);
        const int stepY = delta.y > 0.f ? 1 : (delta.y < 0.f ? -1 : 0);
        constexpr float infinity = std::numeric_limits<float>::infinity();
        // Fraction of the segment to cross one tile, and to reach the first boundary.
        const float tDeltaX = stepX ? i_tileSize / std::abs(delta.x) : infinity;
        const float tDeltaY = stepY ? i_tileSize / std::abs(delta.y) : infinity;
        float tMaxX = stepX > 0 ? ((x + 1) * i_tileSize - i_start.x) / delta.x
                                : (stepX < 0 ? (x * i_tileSize - i_start.x) / delta.x : infinity);
        float tMaxY = stepY > 0 ? ((y + 1) * i_tileSize - i_start.y) / delta.y
                                : (stepY < 0 ? (y * i_tileSize - i_start.y) / delta.y : infinity);
        const int maxSteps = std::abs(endX - x) + std::abs(endY - y) + 2;
        for (int step = 0; step <= maxSteps; ++step) {
            sf::FloatRect local;
            if (i_query(x, y, local)) {
                const sf::FloatRect world(x * i_tileSize + local.left, y * i_tileSize + local.top,
                                          local.width, local.height);
                const Hit hit = SegmentVersusRect(i_start, i_end, world);
                if (hit.m_hit) { return hit; }
            }
            if (x == endX && y == endY) { break; }
            if (tMaxX < tMaxY) {
                if (tMaxX > 1.f) { break; }
                tMaxX += tDeltaX;
                x += stepX;
            } else {
                if (tMaxY > 1.f) { break; }
                tMaxY += tDeltaY;
                y += stepY;
            }
        }
        return none;
    }

    sf::Vector2f DirectionFromAngle(float i_angle) {
        return {std::cos(i_angle), std::sin(i_angle)};
    }

    float AngleOf(sf::Vector2f i_direction) {
        return std::atan2(i_direction.y, i_direction.x);
    }
}
