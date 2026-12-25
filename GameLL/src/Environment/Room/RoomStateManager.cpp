//
// Created by mariakutran on 23.12.2026.
//

#include "RoomStateManager.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_set>

void RoomStateManager::LoadRooms(const std::string &i_map,
                                 const std::vector<RoomDefinition> &i_rooms) {
    if (i_map.empty()) {
        throw std::invalid_argument("Empty map");
    }
    std::unordered_set<std::string> ids;
    for (const auto &room: i_rooms) {
        if (!std::isfinite(room.bounds.left) ||
            !std::isfinite(room.bounds.top) ||
            !std::isfinite(room.bounds.width) ||
            !std::isfinite(room.bounds.height) ||
            room.bounds.width <= 0.f ||
            room.bounds.height <= 0.f) {
            throw std::invalid_argument(
                "Invalid room bounds"
            );
        }
        if (room.id.empty() || !ids.insert(room.id).second) {
            throw std::invalid_argument(
                "Invalid or duplicate room ID"
            );
        }
        if (!std::isfinite(room.baseDanger)) {
            throw std::invalid_argument(
                "Invalid room base danger"
            );
        }
        if (room.bounds.width <= 0 || room.bounds.height <= 0) {
            throw std::invalid_argument(
                "invalide room s bounds");
        }
    }
    UnloadRooms();
    m_currentMap = i_map;
    m_rooms = i_rooms;

    auto &states = m_states[m_currentMap];
    for (const auto &room: m_rooms) {
        auto [it,inserted] = states.try_emplace(room.id);
        if (inserted) {
            it->second.dangerLevel = std::clamp(room.baseDanger, 0.f, 1.f);
        }
    }
}


const RoomDefinition *RoomStateManager::Locate(
    const sf::Vector2f &i_position) const {
    for (const auto &room: m_rooms) {
        if (room.bounds.contains(i_position)) {
            return &room;
        }
    }
    return nullptr;
}

std::optional<RoomTransition> RoomStateManager::Update(
    const sf::Vector2f &i_playerPosition,
    float i_deltaTime) {
    if (m_currentMap.empty()) {
        return std::nullopt;
    }
    const RoomDefinition *room = Locate(i_playerPosition);
    const std::string nextRoom = room ? room->id : "";
    std::optional<RoomTransition> transition;
    if (nextRoom != m_currentRoom) {
        if (!m_currentRoom.empty()) {
            auto &previousState =
                    m_states.at(m_currentMap).at(m_currentRoom);
            previousState.currentVisitTime = 0.f;
        }
        RoomTransition change;
        change.previousRoom = m_currentRoom;
        change.currentRoom = nextRoom;
        m_currentRoom = nextRoom;
        if (!m_currentRoom.empty()) {
            auto &state = m_states.at(m_currentMap).at(m_currentRoom);
            ++state.visitCount;
            state.visited = true;
            state.currentVisitTime = 0.f;
            change.visitIndex = state.visitCount;
        }
        transition = change;
    }
    if (!m_currentRoom.empty() &&
        std::isfinite(i_deltaTime) &&
        i_deltaTime > 0.f) {
        auto &state = m_states.at(m_currentMap).at(m_currentRoom);
        state.totalTimeSpent += i_deltaTime;
        state.currentVisitTime += i_deltaTime;
    }
    return transition;
}

const RoomDefinition *RoomStateManager::GetCurrentRoom() const {
    if (m_currentRoom.empty()) {
        return nullptr;
    }
    for (const auto &room: m_rooms) {
        if (room.id == m_currentRoom) {
            return &room;
        }
    }
    return nullptr;
}

const RoomState *RoomStateManager::GetRoomState(const std::string &i_room) const {
    const auto map = m_states.find(m_currentMap);
    if (map == m_states.end()) { return nullptr; }
    const auto room = map->second.find(i_room);
    if (room == map->second.end()) { return nullptr; }
    return &room->second;
}

const RoomState *RoomStateManager::GetCurrentRoomState() const {
    if (m_currentRoom.empty()) { return nullptr; }
    return GetRoomState(m_currentRoom);
}

bool RoomStateManager::IsSafeRoom() const {
    const RoomDefinition *room = GetCurrentRoom();
    return room && room->safeRoom;
}


void RoomStateManager::SetDangerLevel(const
                                      std::string &i_roomId, float i_dangerLevel) {
    if (!std::isfinite(i_dangerLevel)) {
        return;
    }
    auto mapIt = m_states.find(m_currentMap);
    if (mapIt == m_states.end()) { return; }
    auto roomIt = mapIt->second.find(i_roomId);
    if (roomIt == mapIt->second.end()) { return; }
    roomIt->second.dangerLevel = std::clamp(i_dangerLevel, 0.f, 1.f);
}

void RoomStateManager::ResetSession() {
    m_states.clear();
    m_currentRoom.clear();
    if (m_currentMap.empty()) { return; }
    auto &states = m_states[m_currentMap];
    for (const auto &room: m_rooms) {
        RoomState state;
        state.dangerLevel = std::clamp(room.baseDanger, 0.f, 1.f);
        states.emplace(room.id, state);
    }
}


void RoomStateManager::UnloadRooms() {
    if (!m_currentMap.empty() &&
        !m_currentRoom.empty()) {
        auto mapIt = m_states.find(m_currentMap);

        if (mapIt != m_states.end()) {
            auto roomIt =
                    mapIt->second.find(m_currentRoom);

            if (roomIt != mapIt->second.end()) {
                roomIt->second.currentVisitTime = 0.f;
            }
        }
    }

    m_rooms.clear();

    m_currentRoom.clear();

    m_currentMap.clear();
}
