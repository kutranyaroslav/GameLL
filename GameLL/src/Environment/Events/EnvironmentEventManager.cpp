//
// Created by mariakutran on 24.12.2026.
//

#include "EnvironmentEventManager.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include "dev/Profiler.h"
EnvironmentEventManager::EnvironmentEventManager
(const EnvironmentEventManagerConfig &i_config)
    :m_config(i_config)
{
    if (m_config.maxActiveEvents == 0) {
        throw std::invalid_argument("maxActiveEvents must be greater than zero");
    }
}

EnvironmentEventManager::~EnvironmentEventManager() {
    CancelAll();
}

bool EnvironmentEventManager::RegisterHandler(EnvironmentEventType i_type,
    std::unique_ptr<IEnvironmentEventHandler> i_handler) {
    if (!i_handler) {
        return false;
    }
    if (m_handlers.find(i_type) != m_handlers.end()) {
        return false;
    }
    m_handlers.emplace(i_type,std::move(i_handler));
    return true;
}

EnvironmentEventId EnvironmentEventManager::StartEvent(const EnvironmentEventRequest &i_request) {
    GAMELL_PROFILE_SCOPE("Environment / Start Event");
    if (i_request.decision.eventId.empty() ||
        i_request.decision.roomId.empty()) {
        return INVALID_EVENT_ID;
    }
    if (!std::isfinite(i_request.duration)||
        i_request.duration <= 0.0) {
        return INVALID_EVENT_ID;;
    }
    if (!std::isfinite(i_request.decision.intencity)) {
        return INVALID_EVENT_ID;
    }
    if (m_activeEvents.size() >=
        m_config.maxActiveEvents) {

        return INVALID_EVENT_ID;
        }

    if (!m_config.allowDuplicateEvents &&
        HasDuplicate(i_request.decision)) {

        return INVALID_EVENT_ID;
        }
    auto* handler = FindHandler(i_request.decision.type);
    if (!handler){return INVALID_EVENT_ID;}
    if (m_nextId == INVALID_EVENT_ID) {
        return INVALID_EVENT_ID;
    }
    ActiveEnvironmentEvent event;
    event.instanceId = m_nextId++;
    event.decision = i_request.decision;
    event.decision.intencity = std::clamp(
        event.decision.intencity,
        0.f,
        1.f
    );
    event.duration = i_request.duration;
    event.elapsedTime = 0.f;
    event.status = EventStatus::Pending;
    const auto instanceId = event.instanceId;
    auto[it,inserted] = m_activeEvents.emplace(
        instanceId
    ,std::move(event));
    if (!inserted) {
        return INVALID_EVENT_ID;
    }
    if (!handler->OnStart(it->second)) {
        it->second.status = EventStatus::Failed;
        handler->OnCancel(it->second);
        m_activeEvents.erase(it);
        return INVALID_EVENT_ID;
    }
    it->second.status = EventStatus::Running;
    return instanceId;

}

void EnvironmentEventManager::Update(float i_deltaTime) {
    GAMELL_PROFILE_SCOPE("Environment/ Update Events");
    if (!std::isfinite(i_deltaTime)||
        i_deltaTime <= 0.f || m_activeEvents.empty()) {
        return;
    }
    std::vector<EnvironmentEventId> finishedEvents;
    finishedEvents.reserve(m_activeEvents.size());
    for (auto& [id, event] : m_activeEvents) {
        if (event.status != EventStatus::Pending) {
            continue;
        }
        auto * handler = FindHandler(event.decision.type);
        if (!handler) { continue;}
        const float remainingTime = std::max(0.f, event.duration - event.elapsedTime );
        const float step = std::min(i_deltaTime, remainingTime);
        event.elapsedTime = std::min(event.duration, event.elapsedTime + step);
        handler->OnUpdate(event, step);
        if (event.elapsedTime >= event.duration) {
            finishedEvents.push_back(id);
        }
    }

    for (const auto id: finishedEvents) {
        FinishEvent(id);
    }
}

bool EnvironmentEventManager::CancelEvent(EnvironmentEventId i_instanceId) {
    GAMELL_PROFILE_SCOPE("Environment / Cancel Event");
    auto it = m_activeEvents.find(i_instanceId);
    if (it == m_activeEvents.end()){ return false;}
    auto& event = it->second;
    event.status = EventStatus::Cancelled;
    auto* handler = FindHandler(event.decision.type);
    if (!handler){return false;}
    handler->OnCancel(event);
    m_activeEvents.erase(it);
    return true;

}

void EnvironmentEventManager::CancelAll() {
    while (!m_activeEvents.empty()) {
        const auto id =
            m_activeEvents.begin()->first;
        CancelEvent(id);
    }
}

void EnvironmentEventManager::Clear() {
    CancelAll();
    m_handlers.clear();
}

bool EnvironmentEventManager::IsActive(EnvironmentEventId i_instanceId) const {
    auto itr = m_activeEvents.find(i_instanceId);
    return itr != m_activeEvents.end();
}

const ActiveEnvironmentEvent * EnvironmentEventManager::GetEvent(EnvironmentEventId i_instanceId) const {
    auto itr = m_activeEvents.find(i_instanceId);
    if (itr == m_activeEvents.end()){return nullptr;}
    return &itr->second;
}

std::size_t EnvironmentEventManager::GetActiveEventCount() const {
    return m_activeEvents.size();
}

IEnvironmentEventHandler * EnvironmentEventManager::FindHandler
(EnvironmentEventType i_type) const {
    const auto it = m_handlers.find(i_type);
    if (it == m_handlers.end()) {return nullptr;}
    return it->second.get();
}


bool EnvironmentEventManager::HasDuplicate(const DirectionDecision &i_decision) const {
    for (const auto& [id, event] : m_activeEvents) {
        if (event.decision.eventId == i_decision.eventId &&
            event.decision.roomId == i_decision.roomId) {
            return true;
        }
    }
    return false;
}

void EnvironmentEventManager::FinishEvent(EnvironmentEventId i_instanceId) {
    GAMELL_PROFILE_SCOPE("Environment / Finish Event");
    auto it = m_activeEvents.find(i_instanceId);
    if (it == m_activeEvents.end()) {return;}
    auto& event = it->second;
    event.status =  EventStatus::Completed;
    auto * handler = FindHandler(event.decision.type);
    if (!handler){return;}
    handler->OnFinish(event);
    m_activeEvents.erase(i_instanceId);

}
