#pragma once
#include <sstream>
#include <functional>
#include <cmath>
#include "SFML/Graphics.hpp"
class SpriteSheet;

using Frame = unsigned int;

class Anim_Base {
    friend class SpriteSheet;

public:
    Anim_Base();

    virtual ~Anim_Base();

    bool IsInAction();

    bool IsPlaying();

    bool CheckMoved();

    void Play();

    void Pause();

    void Reset();

    void Stop();

    virtual void Update(const sf::Time &i_dT);

    // Called synchronously while GetCurrentFrame/IsInAction still refer to
    // the frame entered. Returning false ends delivery if a listener switches clips.
    void Advance(sf::Time dt, const std::function<bool(Frame)> &onFrame);

    friend std::stringstream &operator >>(std::stringstream &i_stream, Anim_Base &a) {
        a.ReadIn(i_stream);
        // Sheet units stay seconds. Convert once, at the same precision as sf::Time.
        a.m_periodUs = std::isfinite(a.m_frameTime) && a.m_frameTime >= 1.e-6 &&
                       a.m_frameTime <= 86400. ? std::llround(a.m_frameTime * 1.e6) : 0;
        if (!a.m_periodUs) { i_stream.setstate(std::ios::failbit); }
        return i_stream;
    }

    void SetLooping(const bool &i_loop);

    void SetSpriteSheet(SpriteSheet *i_spriteSheet);

    bool SetFrame(const unsigned int &frame) { return SetFrame(frame, m_endFrameEast); }
    bool SetFrame(const unsigned int &frame, const unsigned int &end);

    void SetName(const std::string &i_name);

    std::string GetName();

    Frame GetCurrentFrame();

    // Progress in the current playback, including wraps. Reset starts a new sample.
    sf::Int64 Transitions() const { return m_transitions; }
    sf::Int64 PhaseUs() const { return m_elapsedUs; }
    sf::Int64 PeriodUs() const { return m_periodUs; }

protected:
    virtual void FrameStep() = 0;

    virtual void CropSprite() = 0;

    virtual void ReadIn(std::stringstream &i_stream) = 0;

    Frame m_currentFrame;
    Frame m_startFrame;
    Frame m_endFrameEast;
    Frame m_endFrameEastSouth;
    Frame m_endFrameEastNorth;
    Frame m_endFrameWest;
    Frame m_endFrameWestSouth;
    Frame m_endFrameWestNorth;
    Frame m_endFrameNorth;
    Frame m_endFrameSouth;
    Frame m_rowFrame;
    int m_frameActionStart;
    int m_frameActionEnd;
    double m_frameTime = 0;
    sf::Int64 m_periodUs = 0, m_elapsedUs = 0, m_cycleUs = 0;
    sf::Int64 m_transitions = 0;
    bool m_loop;
    bool m_playing;
    bool m_hasMoved;
    std::string m_name;
    SpriteSheet *m_spriteSheet;
};
