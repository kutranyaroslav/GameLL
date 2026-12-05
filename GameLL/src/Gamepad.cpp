#include "Gamepad.h"

#include <SFML/Window/Joystick.hpp>
#include <algorithm>
#include <cmath>

namespace Gamepad {
    sf::Vector2f ApplyDeadZone(sf::Vector2f i_raw, float i_deadZone) {
        i_raw.x = std::clamp(i_raw.x, -1.f, 1.f);
        i_raw.y = std::clamp(i_raw.y, -1.f, 1.f);
        const float length = std::sqrt(i_raw.x * i_raw.x + i_raw.y * i_raw.y);
        if (length <= i_deadZone || length <= 0.f || i_deadZone >= 1.f) { return {0.f, 0.f}; }
        const float scaled = std::min(1.f, (length - i_deadZone) / (1.f - i_deadZone));
        return {i_raw.x / length * scaled, i_raw.y / length * scaled};
    }

    sf::Vector2f ReadMovement(float i_deadZone) {
        for (unsigned int id = 0; id < sf::Joystick::Count; ++id) {
            if (!sf::Joystick::isConnected(id)) { continue; }
            if (!sf::Joystick::hasAxis(id, sf::Joystick::X) || !sf::Joystick::hasAxis(id, sf::Joystick::Y)) {
                continue;
            }
            const sf::Vector2f raw(sf::Joystick::getAxisPosition(id, sf::Joystick::X) / 100.f,
                                   sf::Joystick::getAxisPosition(id, sf::Joystick::Y) / 100.f);
            return ApplyDeadZone(raw, i_deadZone);
        }
        return {0.f, 0.f};
    }
}
