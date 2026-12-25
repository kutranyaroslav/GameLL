//
// Created by mariakutran on 24.12.2026.
//

#ifndef GAMELL_ENVIRONMENTEVENTMANAGER_H
#define GAMELL_ENVIRONMENTEVENTMANAGER_H
#pragma once
#include "EventTypes.h"
#include "IEnvironmentEventHandler.h"
#include <cstddef>
#include <memory>
#include <unordered_map>
#include <vector>

class EnvironmentEventManager {
public:
    explicit EnvironmentEventManager(const
        EnvironmentEventManagerConfig& i_config =
        EnvironmentEventManagerConfig{});
    ~EnvironmentEventManager();
    bool RegisterHandler(EnvironmentEventType i_type,
        std::unique_ptr<IEnvironmentEventHandler> i_handler);

    EnvironmentEventId StartEvent(const EnvironmentEventRequest& i_request);

    void Update(float i_deltaTime);

    bool CancelEvent(EnvironmentEventId i_instanceId);

    void CancelAll();

    void Clear();

    bool IsActive(EnvironmentEventId i_instanceId)const ;
    const ActiveEnvironmentEvent* GetEvent(EnvironmentEventId i_instanceId) const;
    std::size_t GetActiveEventCount() const;
private:
    IEnvironmentEventHandler* FindHandler(EnvironmentEventType i_type) const;
    bool HasDuplicate(const DirectionDecision& i_decision) const;
    void FinishEvent(EnvironmentEventId i_instanceId);

    EnvironmentEventManagerConfig m_config;
    EnvironmentEventId m_nextId = 1;

    std::unordered_map<EnvironmentEventType, std::unique_ptr<IEnvironmentEventHandler>> m_handlers;
    std::unordered_map<EnvironmentEventId, ActiveEnvironmentEvent> m_activeEvents;
};


#endif //GAMELL_ENVIRONMENTEVENTMANAGER_H
