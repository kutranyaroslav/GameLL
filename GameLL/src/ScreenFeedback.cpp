#include "ScreenFeedback.h"

#include <algorithm>
#include <cmath>

void ScreenFeedback::AddTrauma(float i_amount) {
    if (i_amount <= 0.f) { return; }
    m_trauma = std::min(1.f, m_trauma + i_amount);
}

void ScreenFeedback::Flash(const sf::Color &i_color, float i_seconds) {
    if (i_seconds <= 0.f || i_color.a == 0) { return; }
    m_flashColor = i_color;
    m_flashDuration = i_seconds;
    m_flashLeft = i_seconds;
}

void ScreenFeedback::Update(float i_dT) {
    if (i_dT <= 0.f) { return; }
    m_time += i_dT;
    m_trauma = std::max(0.f, m_trauma - TraumaDecayPerSecond * i_dT);
    m_flashLeft = std::max(0.f, m_flashLeft - i_dT);
}

sf::Vector2f ScreenFeedback::GetShakeOffset() const {
    if (!m_shakeEnabled || m_trauma <= 0.f) { return {0.f, 0.f}; }
    const float strength = m_trauma * m_trauma * MaxShakeOffset;
    // Smooth pseudo-noise from incommensurate sines: no random jumps between frames.
    const float x = std::sin(m_time * 41.f) * 0.6f + std::sin(m_time * 67.f + 1.3f) * 0.4f;
    const float y = std::sin(m_time * 53.f + 2.1f) * 0.6f + std::sin(m_time * 79.f + 0.7f) * 0.4f;
    return {x * strength, y * strength};
}

sf::Color ScreenFeedback::GetFlashColor() const {
    if (m_flashLeft <= 0.f || m_flashDuration <= 0.f) { return sf::Color::Transparent; }
    sf::Color color = m_flashColor;
    const float remaining = m_flashLeft / m_flashDuration;
    color.a = static_cast<sf::Uint8>(static_cast<float>(m_flashColor.a) * remaining * remaining);
    return color;
}
