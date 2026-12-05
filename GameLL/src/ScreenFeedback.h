#pragma once
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

// Short screen effects that tell the player something happened: a camera shake
// and a coloured flash, both fading out on their own.
//
// Shake follows the "trauma" model: hits add trauma (0..1) that decays
// linearly, and the offset grows with trauma squared, so small hits barely
// move the camera and big ones clearly do.
class ScreenFeedback {
public:
    // i_amount is added to the current trauma, which is capped at 1.
    void AddTrauma(float i_amount);

    // Overlay i_color, fading its alpha to zero over i_seconds.
    void Flash(const sf::Color &i_color, float i_seconds);

    void Update(float i_dT);

    // Camera offset in world units for this frame; zero when shake is disabled.
    sf::Vector2f GetShakeOffset() const;

    // The overlay colour for this frame; alpha 0 when there is no flash.
    sf::Color GetFlashColor() const;

    float GetTrauma() const { return m_trauma; }

    // Accessibility: players can turn camera shake off in settings.cfg.
    void SetShakeEnabled(bool i_enabled) { m_shakeEnabled = i_enabled; }

    static constexpr float MaxShakeOffset = 6.f;  // world units at full trauma
    static constexpr float TraumaDecayPerSecond = 1.6f;

private:
    float m_trauma = 0.f;
    float m_time = 0.f;
    sf::Color m_flashColor = sf::Color::Transparent;
    float m_flashLeft = 0.f;
    float m_flashDuration = 0.f;
    bool m_shakeEnabled = true;
};
