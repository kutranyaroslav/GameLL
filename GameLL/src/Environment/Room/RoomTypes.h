//
// Created by mariakutran on 23.12.2026.
//

#ifndef GAMELL_ROOMTYPES_H
#define GAMELL_ROOMTYPES_H
#include <SFML/Graphics/Rect.hpp>
#include <string>

struct RoomDefinition {
    std::string id;
    std::string name;
    sf::FloatRect bounds;
    bool safeRoom = false;
    float baseDanger = 0.f;
};

struct RoomState {
    std::uint32_t visitCount = 0;
    float totalTimeSpent = 0.f;
    float currentVisitTime =0.f;

    float dangerLevel = 0.f;
    bool visited = false ;
};

struct RoomTransition {
    std::string previousRoom;
    std::string currentRoom;

    std::uint32_t visitIndex = 0;
};
#endif //GAMELL_ROOMTYPES_H
