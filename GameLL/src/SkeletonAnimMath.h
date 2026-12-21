//
// Created by mariakutran on 17.12.2026.
//

#ifndef HUMANOID_E_OBONE_SKELETONANIMMATH_H
#define HUMANOID_E_OBONE_SKELETONANIMMATH_H
#include "SkeletonTypes.h"
#include "SFML/Graphics.hpp"
#include <cmath>
namespace SkeletonAnimMath {
    const float PI  = 3.14159265f;

    Facing8 FacingFromVector(sf::Vector2f vector) {
    float angle = std::atan2(vector.y, vector.x)
                * 180.f / 3.14159265f;

    if (angle < 0.f) {
        angle += 360.f;
    }

    const int sector =
        static_cast<int>(std::floor((angle + 22.5f) / 45.f))
        % 8;

    return static_cast<Facing8>(sector);
}

}



#endif //HUMANOID_E_OBONE_SKELETONANIMMATH_H
