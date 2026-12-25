//
// Created by mariakutran on 24.12.2026.
//

#ifndef GAMELL_EVENTTYPES_H
#define GAMELL_EVENTTYPES_H
#include "Environment/Director/DirectorTypes.h"
#include <cstdint>
#include <string>
using EnvironmentEventId = std::uint64_t;
constexpr EnvironmentEventId INVALID_EVENT_ID = 0;

enum class EventStatus: std::uint8_t {
    Pending,
    Running,
    Completed,
    Cancelled,
    Failed
};
struct EnvironmentEventRequest {
    DirectionDecision decision;
    float duration = 1.f;
};

struct ActiveEnvironmentEvent {
    EnvironmentEventId instanceId = INVALID_EVENT_ID;
    DirectionDecision decision;
    EventStatus status = EventStatus::Pending;
    float duration = 0.f;
    float elapsedTime = 0.f;
};

struct EnvironmentEventManagerConfig {
    std::uint32_t maxActiveEvents = 8;
    bool allowDuplicateEvents = false;
};

#endif //GAMELL_EVENTTYPES_H
