//
// Created by mariakutran on 22.12.2026.
//

#ifndef GAMELL_ENVIRONMENTCONTEXT_H
#define GAMELL_ENVIRONMENTCONTEXT_H
#pragma once
#include "EnvironmentTypes.h"
#include <cstdint>

#include "EnvironmentTypes.h"

namespace gamell::environment {
    struct PlayerSignals {
        float healthDeficit = 0.f;
        float ammoDeficit = 0.f;

        float recentCombat = 0.f;
        float recentDamage = 0.f;

        float darkExposure = 0.f;
        float playerNoise = 0.f;
        float enemyProximity = 0.f;

        float sinceDanger = 0.f;
        float sinceSaveRoom = 0.f;

        float unknownArea = 0.f;
        float storyPressure = 0.f;

        bool alive = true;
        bool combatActive = false;

    };

    struct EnvironmentContext {
        SimTick tick = 0;
        MapEpoch mapEpoch = 0;

        MapId map ;
        RoomId roomId;

        std::uint32_t visitIndex =  0;
        bool safeRoom = false;
        bool threatPresent = false;

        float tension = 8.f;

        gamell::environment::TensionPhase phase = gamell::environment::TensionPhase:: Calm;
        PlayerSignals playerSignals;

    };

}
#endif //GAMELL_ENVIRONMENTCONTEXT_H
