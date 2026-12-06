#pragma once
#include <SFML/System/Vector2.hpp>

// Reads the first connected game controller.
namespace Gamepad {
    // Radial dead zone: stick input shorter than i_deadZone counts as zero and the
    // rest is rescaled to start from zero, so the character never drifts and can
    // still walk slowly. Components are clamped to -1..1.
    sf::Vector2f ApplyDeadZone(sf::Vector2f i_raw, float i_deadZone);

    // Left stick of the first connected controller as -1..1 per axis (x right,
    // y down, like the world), after the dead zone. Zero when none is connected.
    sf::Vector2f ReadMovement(float i_deadZone = 0.25f);

    // Default button numbers in binding_config.cfg (Xbox layout as SFML reports
    // it on Windows and Linux): A 0, B 1, X 2, Y 3, LB 4, RB 5, Back 6, Start 7.
}
