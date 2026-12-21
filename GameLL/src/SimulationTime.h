#pragma once
#include <SFML/System/Time.hpp>
#include <algorithm>

namespace SimulationTime {
    inline sf::Time Clamp(sf::Time elapsed) {
        return sf::microseconds(std::clamp<sf::Int64>(elapsed.asMicroseconds(), 0, 250000));
    }

    // One source of elapsed time. Split long frames without dropping the
    // remainder or quantizing fast rendering to a fixed number of updates.
    template<class Step>
    int Advance(sf::Time elapsed, Step step) {
        const auto us = Clamp(elapsed).asMicroseconds();
        constexpr int limit = 16667;
        const int steps = std::max(1, int((us + limit - 1) / limit));
        for (int i = 0; i < steps; ++i) {
            step(sf::microseconds(us / steps + (i < us % steps)));
        }
        return steps;
    }
}

