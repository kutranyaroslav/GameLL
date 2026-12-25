//
// Created by mariakutran on 23.12.2026.
//

#ifndef GAMELL_ROOMSTATEMANAGER_H
#define GAMELL_ROOMSTATEMANAGER_H
#pragma once
#include "RoomTypes.h"
#include <SFML/System/Vector2.hpp>
#include <unordered_map>
#include <optional>
#include <string>
#include <vector>


class RoomStateManager {
public:
    void LoadRooms(const std::string &i_map,
                   const std::vector<RoomDefinition> &i_rooms);

    void UnloadRooms();

    std::optional<RoomTransition> Update(
        const sf::Vector2f &i_playerPosition,
        float i_deltaTime
    );

    const RoomDefinition *Locate(
        const sf::Vector2f &i_position
    ) const;

    const RoomDefinition *GetCurrentRoom() const;

    const RoomState *GetCurrentRoomState() const;

    const RoomState *GetRoomState(
        const std::string &i_roomId
    ) const;

    bool IsSafeRoom() const;

    void SetDangerLevel(const std::string &i_roomId,
                        float i_dangerLevel);

    void ResetSession();

private:
    std::string m_currentMap;
    std::string m_currentRoom;
    std::vector<RoomDefinition> m_rooms;

    std::unordered_map<std::string,
        std::unordered_map<std::string, RoomState>
    > m_states;
};


#endif //GAMELL_ROOMSTATEMANAGER_H
