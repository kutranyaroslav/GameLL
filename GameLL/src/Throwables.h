#pragma once
#include "Ballistics.h"
#include <SFML/System/Vector2.hpp>

// Physics of thrown objects (grenades) in the top-down world: they move over the
// ground plane, follow an arc in height, bounce off solid tiles and the floor,
// and roll to a stop.
namespace Throwables {
    struct Projectile {
        sf::Vector2f m_position;     // on the ground plane
        sf::Vector2f m_velocity;     // world units per second
        float m_height = 0.f;        // above the ground, for drawing the arc
        float m_verticalSpeed = 0.f; // upwards positive
        bool m_resting = false;      // stopped moving
    };

    constexpr float Gravity = 900.f;      // height units per second squared
    constexpr float FlightTime = 0.55f;   // seconds to reach the target on the first arc

    // A throw from i_from that lands at i_target, or at i_maxRange in its direction
    // if the target is further away.
    Projectile Launch(sf::Vector2f i_from, sf::Vector2f i_target, float i_maxRange);

    // Advances by i_dT. Returns true if the projectile bounced (off a wall or the
    // floor) during this step, for a bounce sound.
    bool Step(Projectile &io_projectile, float i_dT, float i_tileSize, const Ballistics::SolidTileQuery &i_solid);

    // Damage at i_distance from a blast of i_radius: i_maxDamage at the centre,
    // falling to nothing at the edge.
    int BlastDamage(int i_maxDamage, float i_radius, float i_distance);
}
