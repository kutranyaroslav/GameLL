#include "Throwables.h"

#include <algorithm>
#include <cmath>

namespace Throwables {
    Projectile Launch(sf::Vector2f i_from, sf::Vector2f i_target, float i_maxRange) {
        Projectile projectile;
        projectile.m_position = i_from;
        sf::Vector2f offset = i_target - i_from;
        const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y);
        if (distance > i_maxRange && distance > 0.f) { offset *= i_maxRange / distance; }
        projectile.m_velocity = offset / FlightTime;
        projectile.m_height = 8.f;  // leaves the hand above the ground
        projectile.m_verticalSpeed = Gravity * FlightTime * 0.5f - projectile.m_height / FlightTime;
        return projectile;
    }

    bool Step(Projectile &io_projectile, float i_dT, float i_tileSize, const Ballistics::SolidTileQuery &i_solid) {
        if (i_dT <= 0.f || io_projectile.m_resting) { return false; }
        bool bounced = false;
        const sf::Vector2f move = io_projectile.m_velocity * i_dT;
        const Ballistics::Hit wall = Ballistics::TraceTiles(io_projectile.m_position, io_projectile.m_position + move,
                                                            i_tileSize, i_solid);
        if (wall.m_hit) {
            // Back off the wall a little and reflect, losing half the speed.
            io_projectile.m_position = wall.m_point + wall.m_normal * 0.5f;
            const sf::Vector2f v = io_projectile.m_velocity;
            const float along = v.x * wall.m_normal.x + v.y * wall.m_normal.y;
            io_projectile.m_velocity = (v - wall.m_normal * (2.f * along)) * 0.5f;
            bounced = true;
        } else {
            io_projectile.m_position += move;
        }

        io_projectile.m_verticalSpeed -= Gravity * i_dT;
        io_projectile.m_height += io_projectile.m_verticalSpeed * i_dT;
        if (io_projectile.m_height <= 0.f) {
            io_projectile.m_height = 0.f;
            if (io_projectile.m_verticalSpeed < -70.f) {
                io_projectile.m_verticalSpeed = -io_projectile.m_verticalSpeed * 0.35f; // hop
                io_projectile.m_velocity *= 0.4f;
                bounced = true;
            } else {
                io_projectile.m_verticalSpeed = 0.f;
                io_projectile.m_velocity *= std::pow(0.004f, i_dT); // rolling friction
            }
        }
        const float speed = std::sqrt(io_projectile.m_velocity.x * io_projectile.m_velocity.x +
                                      io_projectile.m_velocity.y * io_projectile.m_velocity.y);
        if (io_projectile.m_height == 0.f && io_projectile.m_verticalSpeed == 0.f && speed < 4.f) {
            io_projectile.m_velocity = {0.f, 0.f};
            io_projectile.m_resting = true;
        }
        return bounced;
    }

    int BlastDamage(int i_maxDamage, float i_radius, float i_distance) {
        if (i_radius <= 0.f || i_distance >= i_radius) { return 0; }
        const float t = 1.f - std::max(0.f, i_distance) / i_radius;
        return std::max(1, static_cast<int>(static_cast<float>(i_maxDamage) * t * std::sqrt(t) + 0.5f));
    }
}
