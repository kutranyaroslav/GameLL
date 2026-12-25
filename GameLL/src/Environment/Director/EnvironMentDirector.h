//
// Created by mariakutran on 24.12.2026.
//

#ifndef GAMELL_ENVIRONMENTDIRECTOR_H
#define GAMELL_ENVIRONMENTDIRECTOR_H
#include "DirectorTypes.h"
#include <random>
#include <unordered_map>
#include <optional>
class EnvironMentDirector {
    public:
    explicit EnvironMentDirector(const
        DirectorConfig& i_config = DirectorConfig{});

    bool RegisterEvent(const DirectorEventDefinition& i_event);
    std::optional<DirectionDecision> Update(const
        DirectionContext& i_ctx, float i_deltaTime);
    bool ConfirmEvent(const std::string & i_event);
    void Reset();
    void Clear();
    float GetGlobalCoolDown()const;
    private:

    void UpdateCooldowns(float i_deltaTime);
    bool CanTrigger(const DirectorEventDefinition& i_event,
        const DirectionContext& i_ctx) const;
    float CalculateProbability
    (const DirectionContext& i_ctx)const;
    float CalculateIntensity ( const DirectionContext& i_ctx)const;
    const DirectorEventDefinition* SelectEvent(const DirectionContext& i_ctx);

    DirectorConfig  m_config;
    std::vector<DirectorEventDefinition> m_events;
    std::unordered_map<std::string, DirectorEventState> m_eventStates;

    float m_evaluationTimer = 0.f;
    float m_globalCooldownRemaining = 0.f;

    std::mt19937 m_random;
};


#endif //GAMELL_ENVIRONMENTDIRECTOR_H
