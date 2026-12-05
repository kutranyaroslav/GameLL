//
// Created by mariakutran on 24.11.2026.
//

#include "Anim_DirectionRows.h"

#include "SpriteSheet.h"
// Anim_Directional.cpp
void Anim_DirectionRows::ReadIn(std::stringstream &stream) {
    Frame lastFrame = 0;
    stream >> m_startFrame >> lastFrame >> m_frameTime
            >> m_frameActionStart >> m_frameActionEnd >> m_loop;

    // All eight directions have the same number of frames on these sheets.
    m_endFrameEast = m_endFrameWest = lastFrame;
    m_endFrameNorth = m_endFrameSouth = lastFrame;
    m_endFrameEastSouth = m_endFrameWestSouth = lastFrame;
    m_endFrameEastNorth = m_endFrameWestNorth = lastFrame;
}

void Anim_DirectionRows::CropSprite() {
    int row = 0;
    switch (m_spriteSheet->GetSpriteDir()) {
        case Direction::Right: row = 0;
            break;
        case Direction::RightDown: row = 1;
            break;
        case Direction::Down: row = 2;
            break;
        case Direction::LeftDown: row = 3;
            break;
        case Direction::Left: row = 4;
            break;
        case Direction::LeftUp: row = 5;
            break;
        case Direction::Up: row = 6;
            break;
        case Direction::RightUp: row = 7;
            break;
    }
    //temp solution for open source to delete this
    if (GetName() == "Targeting_Run") {
        row = (row + 2) % 8;
    }
    const auto size = m_spriteSheet->GetSpriteSize();
    m_spriteSheet->CropSprite(sf::IntRect(
        static_cast<int>(m_currentFrame) * size.x,
        row * size.y,
        size.x,
        size.y
    ));
}
