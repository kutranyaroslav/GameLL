//
// Created by mariakutran on 25.12.2026.
//

#ifndef GAMELL_EVENTLIFECYCLE_H
#define GAMELL_EVENTLIFECYCLE_H
#pragma once
#include <cstdint>


enum class EventPhase : std::uint8_t {
    Preparation,
    RampUp,
    Active,
    RampDown,
    Completed
};

enum class EventEasing: std::uint8_t {
    Linear,
    EaseIn,
    EaseOut,
    SmoothStep
};

struct EventLifecycleConfig {
    float preparationDuration = 0.f;
    float rampUpDuration = 0.f;
    float activeDuration = 0.f;
    float rampDownDuration = 0.f;
    EventEasing rampUpEasing = EventEasing::SmoothStep;
    EventEasing rampDownEasing = EventEasing::SmoothStep;
};

struct  EventLifecycleState {
    EventPhase phase = EventPhase::Preparation;
    float phaseElapsedTime = 0.f;
    float totalELapsedTime = 0.f;
    float phaseProgress =0.f;
    float intensityMultiplier = 0.f;
};


#endif //GAMELL_EVENTLIFECYCLE_H
