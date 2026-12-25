//
// Created by mariakutran on 25.12.2026.
//

#include "EventLifecycleFSM.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>
EventLifecycleFSM::EventLifecycleFSM(const EventLifecycleConfig &i_config):
m_config(i_config){
    ValidateConfig();
    Reset();
}

void EventLifecycleFSM::Reset() {

}

void EventLifecycleFSM::Update(float i_deltaTime) {
}

bool EventLifecycleFSM::IsCompleted() const {
    return m_state.phase == EventPhase::Completed;
}

EventPhase EventLifecycleFSM::GetPhase() const {
}

float EventLifecycleFSM::GetPhaseProgress() const {
}

float EventLifecycleFSM::GetIntensityMultiplier() const {
}

float EventLifecycleFSM::GetTotalElapsed() const {
}

float EventLifecycleFSM::GetTotalDuration() const {
    return m_config.preparationDuration +
        m_config.rampUpDuration +
            m_config.activeDuration +
                m_config.rampDownDuration;
}

const EventLifecycleState & EventLifecycleFSM::GetState() const {
    return m_state;
}

void EventLifecycleFSM::ValidateConfig() const {
    const auto isValidDuration = [](float i_duration) {
        return std::isfinite(i_duration) && i_duration >= 0.f;
    };
    if (!isValidDuration(
            m_config.preparationDuration) ||

        !isValidDuration(
            m_config.rampUpDuration) ||

        !isValidDuration(
            m_config.activeDuration) ||

        !isValidDuration(
            m_config.rampDownDuration)) {

        throw std::invalid_argument(
            "Invalid event lifecycle duration"
        );}
    const float totalDuration = GetTotalDuration();
    if (!std::isfinite(totalDuration) || totalDuration < 0.f) {
        throw std::invalid_argument("Invalid total event duration");
    }


}

void EventLifecycleFSM::AdvancePhase() {
    switch (m_state.phase) {
        case EventPhase::Preparation:
            m_state.phase = EventPhase::RampUp;
            break;
        case EventPhase::RampUp:
            m_state.phase = EventPhase::Active;
            break;
        case EventPhase::Active:
            m_state.phase = EventPhase::RampDown;
            break;
        case EventPhase::RampDown:
            m_state.phase = EventPhase::Completed;
            break;
        case EventPhase::Completed:
            return;
        default:
            break;
    }
    m_state.phaseElapsedTime = 0.f;
    m_state.phaseProgress = 0.f;
}

void EventLifecycleFSM::SkipEmptyPhase() {
    while (
        m_state.phase != EventPhase::Completed &&
        GetPhaseDuration() <= 0.f
    ) {
        AdvancePhase();
    }
}

void EventLifecycleFSM::UpdatePhaseValues() {
    if (m_state.phase == EventPhase::Completed) {
        m_state.phaseProgress = 1.f;
        m_state.intensityMultiplier = 0.f;
        return;
    }
    const float duration = GetPhaseDuration();
    m_state.phaseProgress = duration > 0.f ?
    std::clamp(m_state.phaseElapsedTime/ duration, 0.f, 1.f)
    : 1.f; 

}

float EventLifecycleFSM::GetPhaseDuration() const {
    switch (m_state.phase) {
        case EventPhase::Preparation:
            return m_config.preparationDuration;
        case EventPhase::RampUp:
            return m_config.rampUpDuration;
        case EventPhase::Active:
            return m_config.activeDuration;
        case EventPhase::RampDown:
            return m_config.rampDownDuration;
        case EventPhase::Completed:
            return 0.f;
        default:
            break;
    }
    return 0.f;
}

float EventLifecycleFSM::ApplyEasing(float i_progress, EventEasing i_easing) {
    const float t = std::clamp(i_progress, 0.f, 1.f);
    switch (i_easing) {
        case EventEasing::Linear:
            return t;
        case EventEasing::EaseIn:
            return t * t;
        case EventEasing::EaseOut:
            return 1.f - (1.f - t) * (1.f- t);
        case EventEasing::SmoothStep:
            return t * t * (3.f - 2.f * t);
        default:
            break;
    }
    return t;

}
