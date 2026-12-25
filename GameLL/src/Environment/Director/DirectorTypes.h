//
// Created by mariakutran on 24.12.2026.
//

#ifndef GAMELL_DIRECTORTYPES_H
#define GAMELL_DIRECTORTYPES_H
#include <cstdint>
#include <string>

enum class EnvironmentEventType : std::uint8_t {
    LightFlicker,
    LightFailure,
    AmbientNoise,
    DistantScream,
    PowerFailure,
    SteamLeak,
    EnvironmentalImpact,
    Silence
};

struct DirectorEventDefinition {
    std::string id;
    EnvironmentEventType type = EnvironmentEventType::AmbientNoise;
    float minTension = 0.f;
    float maxTension = 1.f;
    float minDanger = 0.f;
    float minRoomTime = 0.f;
    std::uint32_t minVisitCount = 1 ;
    float weight = 1.f;
    float cooldown = 30.f;
    bool allowInSaveRoom = false;
};

struct DirectorEventState {
    float cooldownRemaining = 0.f;
    std::uint32_t executionTime = 0;

};

struct DirectionDecision {
    std::string eventId ;
    std::string roomId ;
    float intencity = 0.f;
    EnvironmentEventType type = EnvironmentEventType::AmbientNoise;
};

struct DirectionContext {
    std::string roomId;
    float tension = 0.f;
    float danger = 0.f;
    float roomTime =0.f;
    std::uint32_t visitCount = 0;
    bool safeRoom = false;
};

struct DirectorConfig {
    float evaluationInterval  = 2.f;
    float globalCooldown = 20.f;
    float baseProbability = 0.08f;
    float tensionInfluence = 0.25f ;
    float dangerInfluence = 0.15f ;

};


#endif //GAMELL_DIRECTORTYPES_H
