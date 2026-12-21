#include "Anim_Base.h"
#include "SpriteSheet.h"
#include "dev/Profiler.h"
#include <algorithm>

Anim_Base::Anim_Base() : m_currentFrame(0), m_startFrame(0),
    m_endFrameEast(0), m_endFrameEastSouth(0), m_endFrameEastNorth(0),
    m_endFrameWest(0), m_endFrameWestSouth(0), m_endFrameWestNorth(0),
    m_endFrameNorth(0), m_endFrameSouth(0), m_rowFrame(0),
    m_frameActionStart(-1), m_frameActionEnd(-1), m_loop(false), m_playing(false),
    m_hasMoved(false), m_spriteSheet(nullptr) {}

Anim_Base::~Anim_Base() {
}

void Anim_Base::SetSpriteSheet(SpriteSheet *i_spriteSheet) {
    m_spriteSheet = i_spriteSheet;
}

bool Anim_Base::SetFrame(const unsigned int &frame, const unsigned int &end) {
    if (frame < std::min(m_startFrame, end) || frame > std::max(m_startFrame, end)) { return false; }
    m_currentFrame = frame;
    m_hasMoved = true;
    return true;
}

void Anim_Base::SetName(const std::string &i_name) {
    m_name = i_name;
}

std::string Anim_Base::GetName() { return m_name; }

bool Anim_Base::IsInAction() {
    if (m_frameActionStart == -1 || m_frameActionEnd == -1) {
        return true;
    }
    return (m_currentFrame >= m_frameActionStart && m_currentFrame <= m_frameActionEnd);
}

bool Anim_Base::IsPlaying() { return m_playing; }

bool Anim_Base::CheckMoved() {
    bool result = m_hasMoved;
    m_hasMoved = false;
    return result;
}

void Anim_Base::SetLooping(const bool &i_loop) {
    m_loop = i_loop;
}

void Anim_Base::Play() { m_playing = true; }
void Anim_Base::Pause() { m_playing = false; }

void Anim_Base::Stop() {
    m_playing = false;
    Reset();
}

Frame Anim_Base::GetCurrentFrame() {
    return m_currentFrame;
}

void Anim_Base::Reset() {
    m_currentFrame = m_startFrame;
    m_elapsedUs = m_cycleUs = 0;
    m_transitions = 0;
    m_hasMoved = false;
    CropSprite();
}

void Anim_Base::Update(const sf::Time &dt) {
    Advance(dt, {});
}

void Anim_Base::Advance(sf::Time dt, const std::function<bool(Frame)> &onFrame) {
    if (!m_playing || !m_periodUs || dt <= sf::Time::Zero) { return; }
    m_elapsedUs += dt.asMicroseconds();
    while (m_playing && m_elapsedUs >= m_periodUs) {
        m_elapsedUs -= m_periodUs;
        m_cycleUs += m_periodUs;
        FrameStep();
        // The last frame has now held for its full duration. It was already
        // announced on entry, so completion must not send it again.
        if (!m_playing) { break; }
        CropSprite();
        ++m_transitions;
        GAMELL_PROFILE_COUNT(transitions, 1);
        if (m_currentFrame == m_startFrame) {
            GAMELL_PROFILE_COUNT(cycles, 1);
            GAMELL_PROFILE_COUNT(cycleMs, m_cycleUs / 1000.);
            m_cycleUs = 0;
        }
        if (onFrame) {
            m_hasMoved = false;
            if (!onFrame(m_currentFrame)) { break; }
        }
    }
}
