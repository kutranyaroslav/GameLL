#include "Ballistics.h"
#include "dev/Profiler.h"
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

  std::vector<sf::Vector2f> LightOutline(
    sf::Vector2f i_centre,
    float i_radius,
    float i_tileSize,
    const SolidTileQuery &i_query,
    int i_rays,
    float i_direction,
    float i_arc,
    float i_penetration)
{
    constexpr float tau = 6.2831853f;

    std::vector<sf::Vector2f> outline;

    if (i_radius <= 0.f || i_tileSize <= 0.f) {
        return outline;
    }

    const bool fullCircle = i_arc >= tau - 1e-4f;
    const float start = fullCircle
        ? 0.f
        : i_direction - i_arc * 0.5f;

    const float radiusSquared = i_radius * i_radius;

    std::vector<float> angles;

    const int even = std::max(
        8,
        static_cast<int>(
            static_cast<float>(i_rays) * i_arc / tau
        )
    );

    angles.reserve(even + 1);

    // 1. Generate base rays.
    {
        GAMELL_PROFILE_SCOPE("Lighting / Base Rays");

        for (int i = 0; i <= even; ++i) {
            if (fullCircle && i == even) {
                break;
            }

            angles.push_back(
                i_arc * static_cast<float>(i)
                / static_cast<float>(even)
            );
        }
    }

    bool anySolid = false;

    // 2. Collect obstacle corners.
    {
        GAMELL_PROFILE_SCOPE("Lighting / Scan Tiles");

        if (i_query) {
            const int fromX = static_cast<int>(
                std::floor((i_centre.x - i_radius) / i_tileSize)
            );

            const int toX = static_cast<int>(
                std::floor((i_centre.x + i_radius) / i_tileSize)
            );

            const int fromY = static_cast<int>(
                std::floor((i_centre.y - i_radius) / i_tileSize)
            );

            const int toY = static_cast<int>(
                std::floor((i_centre.y + i_radius) / i_tileSize)
            );

            for (int y = fromY; y <= toY; ++y) {
                for (int x = fromX; x <= toX; ++x) {

                    sf::FloatRect local;

                    if (!i_query(x, y, local)) {
                        continue;
                    }

                    anySolid = true;

                    const float left =
                        x * i_tileSize + local.left;

                    const float top =
                        y * i_tileSize + local.top;

                    const sf::Vector2f corners[4] = {
                        {left, top},
                        {left + local.width, top},
                        {left, top + local.height},
                        {left + local.width, top + local.height}
                    };

                    for (const sf::Vector2f &corner : corners) {

                        const sf::Vector2f to = corner - i_centre;

                        const float distanceSquared =
                            to.x * to.x + to.y * to.y;

                        if (distanceSquared > radiusSquared) {
                            continue;
                        }

                        // Calculate atan2 only once per corner.
                        const float baseAngle =
                            std::atan2(to.y, to.x);

                        for (float nudge : {-0.0015f, 0.0015f}) {

                            float relative =
                                baseAngle + nudge - start;

                            relative = std::fmod(relative, tau);

                            if (relative < 0.f) {
                                relative += tau;
                            }

                            if (relative <= i_arc) {
                                angles.push_back(relative);
                            }
                        }
                    }
                }
            }
        }
    }

    // 3. Sort and remove duplicate rays.
    {
        GAMELL_PROFILE_SCOPE("Lighting / Sort Angles");

        std::sort(angles.begin(), angles.end());

        angles.erase(
            std::unique(angles.begin(), angles.end()),
            angles.end()
        );
    }

    outline.reserve(angles.size());

    // 4. Trace unique rays.
    {
        GAMELL_PROFILE_SCOPE("Lighting / Trace Rays");

        for (float relative : angles) {

            const float angle = start + relative;

            const sf::Vector2f direction(
                std::cos(angle),
                std::sin(angle)
            );

            float distance = i_radius;

            if (anySolid) {

                const Hit hit = TraceTiles(
                    i_centre,
                    i_centre + direction * i_radius,
                    i_tileSize,
                    i_query
                );

                if (hit.m_hit) {
                    distance = std::min(
                        i_radius,
                        hit.m_fraction * i_radius + i_penetration
                    );
                }
            }

            outline.push_back(
                i_centre + direction * distance
            );
        }
    }

    return outline;
}
    sf::Vector2f DirectionFromAngle(float i_angle) {
        return {std::cos(i_angle), std::sin(i_angle)};
    }

    float AngleOf(sf::Vector2f i_direction) {
        return std::atan2(i_direction.y, i_direction.x);
    }
}
