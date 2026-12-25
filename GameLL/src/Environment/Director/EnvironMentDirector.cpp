//
// Created by mariakutran on 24.12.2026.
//

#include "EnvironMentDirector.h"


EnvironMentDirector::EnvironMentDirector
(const DirectorConfig &i_config): m_config(i_config)  {
    if (!std::isfinite(m_config.evaluationInterval)
     || m_config.evaluationInterval  <= 0.f
    ) {
        throw std::invalid_argument{
            "invalide evaluation interval < 0"
        };
    }
    if (!std::isfinite(m_config.globalCooldown)
        || m_config.globalCooldown < 0
    ) {
        throw std::invalid_argument{
            "invalid global cooldown < 0"
        };
    }
    if (!std::isfinite(m_config.baseProbability) ||
        !std::isfinite(m_config.tensionInfluence) ||
        !std::isfinite(m_config.dangerInfluence)) {

        throw std::invalid_argument(
            "Invalid director probability configuration"
        );
        }
    m_config.baseProbability = std::clamp(m_config.baseProbability,
        0.f , 1.f
        );
    m_config.tensionInfluence = std::clamp(m_config.tensionInfluence, 0.f, 1.f);
    m_config.dangerInfluence = std::clamp(m_config.dangerInfluence, 0.f , 1.f);
}

bool EnvironMentDirector::RegisterEvent(const DirectorEventDefinition &i_event) {
    if (i_event.id.empty()) {
        return false;
    }
    if (m_eventStates.find(i_event.id) != m_eventStates.end()){return false; }
    if (!std::isfinite(i_event.minTension) ||
        !std::isfinite(i_event.maxTension) ||
        !std::isfinite(i_event.minDanger) ||
        !std::isfinite(i_event.minRoomTime) ||
        !std::isfinite(i_event.weight) ||
        !std::isfinite(i_event.cooldown)) {

        return false;
        }
    if (i_event.minTension < 0.f ||
        i_event.maxTension > 1.f ||
        i_event.minTension > i_event.maxTension ||
        i_event.minDanger < 0.f ||
        i_event.minDanger > 1.f ||
        i_event.minRoomTime < 0.f ||
        i_event.weight <= 0.f ||
        i_event.cooldown < 0.f) {

        return false;
        }
    m_events.push_back(i_event);
    m_eventStates.try_emplace(i_event.id);
}

bool EnvironMentDirector::ConfirmEvent(const std::string &i_event) {
    auto stateIt = m_eventStates.find(i_event);
    if (stateIt == m_eventStates.end()){return false;}
    if (m_globalCooldownRemaining > 0 ||
        stateIt->second.cooldownRemaining > 0.f) { return false;}
    for (const auto& event : m_events) {
        if (event.id  != i_event){continue;}
        stateIt->second.cooldownRemaining = event.cooldown;
        ++stateIt->second.executionTime;
        m_globalCooldownRemaining = m_config.globalCooldown;
        m_evaluationTimer = 0.f;
        return true;
    }
    return false;
}

void EnvironMentDirector::Reset() {
    m_evaluationTimer = 0.f;

    m_globalCooldownRemaining = 0.f;

    for (auto& [id, state] : m_eventStates) {

        state = DirectorEventState{};
    }
}

void EnvironMentDirector::Clear() {
    m_events.clear();

    m_eventStates.clear();

    m_evaluationTimer = 0.f;

    m_globalCooldownRemaining = 0.f;
}


float EnvironMentDirector::GetGlobalCoolDown() const {
    return m_globalCooldownRemaining;
}

void EnvironMentDirector::UpdateCooldowns(
    float i_deltaTime
) {
    m_globalCooldownRemaining = std::max(
        0.f,
        m_globalCooldownRemaining - i_deltaTime
    );

    for (auto& [id, state] : m_eventStates) {
        state.cooldownRemaining = std::max(
            0.f,
            state.cooldownRemaining - i_deltaTime
        );
    }
}

bool EnvironMentDirector::CanTrigger
(const DirectorEventDefinition &i_event, const DirectionContext &i_ctx) const {
    if (i_ctx.roomId.empty()){return false;}
    if (i_ctx.safeRoom && !i_event.allowInSaveRoom) {
        return false;
    }
    if (i_ctx.tension < i_event.minTension ||
        i_ctx.tension > i_event.maxTension) {

        return false;
    }
    if (i_ctx.danger < i_event.minDanger) {
        return false;
    }

    if (i_ctx.roomTime < i_event.minRoomTime) {
        return false;
    }

    if (i_ctx.visitCount < i_event.minVisitCount) {
        return false;
    }
    const auto it = m_eventStates.find(i_event.id);
    if (it == m_eventStates.end()){return false;}
    if (it->second.cooldownRemaining > 0.f ) {
        return false;
    }
    return true;

}

float EnvironMentDirector::CalculateProbability(const DirectionContext& i_ctx) const {
     const float tension = std::clamp(i_ctx.tension, 0.f , 1.f);
     const float danger = std::clamp(i_ctx.danger, 0.f, 1.f);
     const float probability = m_config.baseProbability + tension * m_config.tensionInfluence
    + danger * m_config.dangerInfluence;
    return std::clamp(probability, 0.f, 1.f);
}

float EnvironMentDirector::CalculateIntensity(const DirectionContext &i_ctx) const {
    const float tension = std::clamp(i_ctx.tension, 0.f, 1.f);
    const float danger = std::clamp (i_ctx.danger, 0.f,1.f);
    const float intensity = tension * 0.6f + danger * 0.4f;
    return std::clamp(intensity,0.f,1.f);
}

const DirectorEventDefinition * EnvironMentDirector::SelectEvent(const DirectionContext &i_ctx) {
    std::vector< DirectorEventDefinition*> candidates;
    std::vector<double> weights;
    candidates.reserve(m_events.size());
    weights.reserve(m_events.size());
    for (auto& event : m_events) {
        if (!CanTrigger(event, i_ctx)) {
            continue;
        }
        candidates.push_back(&event);
        weights.push_back(event.weight);
    }
    if (candidates.empty()){return nullptr;}
    std::discrete_distribution<std::size_t> distribution { weights.begin(), weights.end()};
    const std::size_t  index = distribution(m_random);
    return candidates[index];
}


std::optional<DirectionDecision> EnvironMentDirector::Update(const
       DirectionContext& i_ctx, float i_deltaTime){
    if (!std::isfinite(i_deltaTime)){return std::nullopt;}
    UpdateCooldowns(i_deltaTime);
    if (m_globalCooldownRemaining> 0) {
        return std::nullopt;
    }
    if (i_ctx.roomId.empty()) {
        return std::nullopt;
    }
    if (!std::isfinite(i_ctx.tension) ||
        !std::isfinite(i_ctx.danger) ||
        !std::isfinite(i_ctx.roomTime)) {
        return std::nullopt;
        }
    m_evaluationTimer += i_deltaTime;

    if (m_evaluationTimer < m_config.evaluationInterval) {
        return std::nullopt;
    }
    m_evaluationTimer = std::fmod(m_evaluationTimer,
        m_config.evaluationInterval);

    const float probability = CalculateProbability(i_ctx);
    std::uniform_real_distribution<float> distribution(0.f,1.f);
    if (distribution(m_random) >= probability ){return std::nullopt;}
    const auto* event = SelectEvent(i_ctx);
    if (!event){return std::nullopt; }
    DirectionDecision decision;
    decision.eventId = event->id;
    decision.roomId = i_ctx.roomId;
    decision.type = event->type;
    decision.intencity = CalculateIntensity(i_ctx);

}
