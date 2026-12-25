//
// Created by mariakutran on 25.12.2026.
//

#ifndef GAMELL_EVENTLIFECYCLEFSM_H
#define GAMELL_EVENTLIFECYCLEFSM_H
#include "EventLifecycle.h"

class EventLifecycleFSM {
public:
    explicit EventLifecycleFSM(const EventLifecycleConfig& i_config=
        EventLifecycleConfig{});
    void Reset();
    void Update(float i_deltaTime);
    bool IsCompleted() const;
    EventPhase GetPhase() const;
    float GetPhaseProgress() const;
    float GetIntensityMultiplier()const;
    float GetTotalElapsed()const;
    float GetTotalDuration()const;
    const EventLifecycleState& GetState()const;
private:
    void ValidateConfig() const;
    void AdvancePhase();
    void SkipEmptyPhase();
    void UpdatePhaseValues();
    float GetPhaseDuration()const;
    static float ApplyEasing(
        float i_progress,
        EventEasing i_easing);
    EventLifecycleConfig m_config;
    EventLifecycleState m_state;
};


#endif //GAMELL_EVENTLIFECYCLEFSM_H
