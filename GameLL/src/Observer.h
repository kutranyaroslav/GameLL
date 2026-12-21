#pragma once
#include "dev/Profiler.h"
#include <vector>
#include <algorithm>
#include <queue>
#include <unordered_map>
#include "EntityMessages.h"
#include "C_State.h"
using MessageType = unsigned int;

struct TwoFloats {
    float x;
    float y;
};

class Observer;
using ObserverContainer = std::vector<Observer *>;

struct Message {
    Message(const MessageType &i_type) : m_type(i_type) {
        m_2F = TwoFloats{0.f, 0.f}; // zeroes every union member
    }

    MessageType m_type;
    int m_sender = -1;
    int m_receiver = -1;
    //used for s_state and s_sound to stop the sounds
    int m_oldState = 0;

    union {
        TwoFloats m_2F;
        bool m_bool;
        int m_int;
        float m_float;
    };
};

class Observer {
public:
    virtual ~Observer();

    virtual void Notify(const Message &i_message) = 0;
};

class Communicator {
public:
    ~Communicator() { m_observers.clear(); };

    bool AddObserver(Observer *i_observer) {
        if (HasObserver(i_observer)) { return false; }
        m_observers.emplace_back(i_observer);
        return true;
    }

    bool RemoveObserver(Observer *i_observer) {
        if (!HasObserver(i_observer)) { return false; }
        auto observer = std::find_if(m_observers.begin(), m_observers.end(), [&i_observer](Observer *o) {
            return o == i_observer;
        });
        if (observer == m_observers.end()) { return false; }
        m_observers.erase(observer);
        return true;
    }

    bool HasObserver(const Observer *i_observer) {
        return std::find_if(m_observers.begin(), m_observers.end(), [&i_observer](Observer *o) {
            return o == i_observer;
        }) != m_observers.end();
    }

    void BroadCast(const Message &i_msg) {
        GAMELL_PROFILE_COUNT(deliveries, m_observers.size());
        for (auto &itr: m_observers) {
            itr->Notify(i_msg);
        }
    }

private:
    ObserverContainer m_observers;
};

using Subscriptions = std::unordered_map<EntityMessage, Communicator>;

class MessageHandler {
public:
    bool Subscribe(const EntityMessage &i_type, Observer *i_observer) {
        return m_communicators[i_type].AddObserver(i_observer);
    }

    bool Unsubscribe(const EntityMessage &i_type, Observer *i_observer) {
        return m_communicators[i_type].RemoveObserver(i_observer);
    }

    void Dispatch(const Message &i_msg) {
        GAMELL_PROFILE_SCOPE_VALUE("Messages / dispatch", i_msg.m_type);
        GAMELL_PROFILE_COUNT(messages, 1);
        auto itr = m_communicators.find((EntityMessage) i_msg.m_type);
        if (itr == m_communicators.end()) { return; }
        itr->second.BroadCast(i_msg);
    }

    void QueueMessage(const Message &i_msg) {
        GAMELL_PROFILE_COUNT(queued, 1);
        m_queuedMessages.push(i_msg);
    }

    void ProcessQueuedMessages() {
        GAMELL_PROFILE_SCOPE_VALUE("Messages / process queue", m_queuedMessages.size());
        while (!m_queuedMessages.empty()) {
            Dispatch(m_queuedMessages.front());
            m_queuedMessages.pop();
        }
    }

private:
    Subscriptions m_communicators;
    std::queue<Message> m_queuedMessages;
};
