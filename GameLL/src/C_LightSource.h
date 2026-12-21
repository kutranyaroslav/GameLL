#pragma once
#include "C_Base.h"
#include <SFML/Graphics.hpp>
#include <atomic>
#include <cstdint>

// Component 8 radius r g b intensity [offsetX offsetY angleRadians arcRadians shadows enabled]
class C_LightSource : public C_Base {
public:
    C_LightSource() : C_Base(Component::LightSource) {}

    void ReadIn(std::stringstream &in) override {
        int r = 255, g = 255, b = 255;
        in >> m_radius >> r >> g >> b >> m_intensity;
        m_colour = sf::Color(static_cast<sf::Uint8>(r), static_cast<sf::Uint8>(g), static_cast<sf::Uint8>(b));
        if (in >> std::ws && !in.eof()) {
            in >> m_offset.x >> m_offset.y >> m_angle >> m_arc >> m_shadows >> m_enabled;
        }
    }

    std::uint64_t Key() const { return m_key; }
    float GetRadius() const { return m_radius; }
    float GetIntensity() const { return m_intensity; }
    const sf::Color &GetColour() const { return m_colour; }
    const sf::Vector2f &GetOffset() const { return m_offset; }
    float Angle() const { return m_angle; }
    float Arc() const { return m_arc; }
    bool Enabled() const { return m_enabled; }
    bool Shadows() const { return m_shadows; }

    void SetRadius(float r) { m_radius = r; }
    void SetIntensity(float intensity) { m_intensity = intensity; }
    void SetColour(const sf::Color &colour) { m_colour = colour; }
    void SetOffset(sf::Vector2f offset) { m_offset = offset; }
    void SetCone(float angle, float arc) { m_angle = angle; m_arc = arc; }
    void SetEnabled(bool on) { m_enabled = on; }
    void SetShadows(bool on) { m_shadows = on; }

private:
    inline static std::atomic<std::uint64_t> s_next{1};
    const std::uint64_t m_key = s_next.fetch_add(1, std::memory_order_relaxed);
    float m_radius = 160.f, m_intensity = 1.f;
    float m_angle = 0.f, m_arc = 6.2831853f;
    bool m_shadows = true, m_enabled = true;
    sf::Color m_colour = sf::Color::White;
    sf::Vector2f m_offset{};
};
