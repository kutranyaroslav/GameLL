#include "Anim_Directional.h"
#include <algorithm>
#include "SpriteSheet.h"

void Anim_Directional::CropSprite() {
    const Frame end = DirectionEnd();
    m_currentFrame = std::clamp(m_currentFrame, std::min(end, m_startFrame), std::max(end, m_startFrame));
    sf::IntRect rect;
    rect = sf::IntRect(m_spriteSheet->GetSpriteSize().x * m_currentFrame,
                       m_spriteSheet->GetSpriteSize().y * (m_rowFrame + (short) m_spriteSheet->GetSpriteDir()),
                       m_spriteSheet->GetSpriteSize().x, m_spriteSheet->GetSpriteSize().y);

    m_spriteSheet->CropSprite(rect);
}

Frame Anim_Directional::DirectionEnd() const {
    switch (m_spriteSheet->GetSpriteDir()) {
        case Direction::Left: return m_endFrameWest;
        case Direction::Up: return m_endFrameNorth;
        case Direction::Down: return m_endFrameSouth;
        default: return m_endFrameEast;
    }
}

void Anim_Directional::FrameStep() {
    const Frame end = DirectionEnd();
    if (m_currentFrame == end) {
        if (m_loop) { SetFrame(m_startFrame, end); }
        else { Pause(); }
        return;
    }
    SetFrame(m_currentFrame < end ? m_currentFrame + 1 : m_currentFrame - 1, end);
}

void Anim_Directional::ReadIn(std::stringstream &i_stream) {
    i_stream >> m_startFrame >>
            m_endFrameEast >> m_endFrameWest >> m_endFrameNorth >> m_endFrameSouth >>
            m_rowFrame >> m_frameTime >> m_frameActionStart >> m_frameActionEnd >> m_loop;
}
