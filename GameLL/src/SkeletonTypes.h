//
// Created by mariakutran on 13.12.2026.
//

#ifndef GAMELL_SKELETONTYPES_H
#define GAMELL_SKELETONTYPES_H
#pragma once
#include <array>
#include <cstdint>
enum class Facing8 : std::uint8_t {
    E  = 0,
    SE = 1,
    S  = 2,
    SW = 3,
    W  = 4,
    NW = 5,
    N  = 6,
    NE = 7
};
// IF U WANNA ADD THE ACTIONS
enum class SkeletonAction : std::uint8_t {
    Idle,
    Walk,
    Run,

    AimIdle,
    AimRun,

    Shoot,
    Reload,
    WeaponSwitch,

    Melee,
    Hurt,
    Death,

    Unsupported,
};

inline constexpr std::array<const char*, 8>
    SkeletonDirectionNames = {
        "E",
        "SE",
        "S",
        "SW",
        "W",
        "NW",
        "N",
        "NE"
    };


#endif //GAMELL_SKELETONTYPES_H
