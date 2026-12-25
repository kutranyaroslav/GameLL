//
// Created by mariakutran on 22.12.2026.
//

#ifndef GAMELL_ENVIRONMENTTYPES_H
#define GAMELL_ENVIRONMENTTYPES_H
#pragma once
#include <cstdint>
#include <string>
namespace gamell::environment {
    using MapId = std::string;
    using RoomId = std::string;
    using Object = std::string;

    using EnvironmentEventId = std::string;
    using FamilyId = std::string;

    using InstanceId = std::uint64_t;
    using StepId = std::uint32_t;
    using SimTick = std::uint64_t;
    using MapEpoch = std::uint64_t;

    enum class TensionPhase: std::uint32_t {
        Calm,
        Unease,
        BuildUp,
        Peak,
        Recovery,
    };
    enum class EventCategory : std::uint8_t {
        Lighting,
        Audio,
        DynamicObject,
        Power,
        VFX,
        Psychological,
        Door,
        Storytelling,
        Scripted
    };
    enum class EventStatus : std::uint8_t {
        Pending,
        Running,
        Completed,
        Cancelled,
        Failed,
    };
    enum class ActionStatus: std::uint8_t {
        Accepted,
        Applied,
        Completed,
        Rejected,
        Cancelled
    };
    enum class PersistencePolicy: std::uint8_t {
        CancelOnUnload,
        Resume,
        PersistentOutcome
    };
    struct ObjectRef {
        Object object;
        MapEpoch mapEpoch = 0;
    };


}
#endif //GAMELL_ENVIRONMENTTYPES_H
