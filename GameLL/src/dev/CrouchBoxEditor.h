#pragma once
#include "../SpriteSheet.h"

class CrouchBoxEditor {
public:
    void Open(TextureManager& textures, SpriteSheet* source, sf::FloatRect viewport);
    bool IsOpen() const { return m_open; }
    void Close();
    void Click(sf::Vector2f point);
    void Drag(sf::Vector2f point);
    void Release(sf::Vector2f point);
    void Update(float seconds);
    void Draw(sf::RenderTarget& target, const sf::Font& font) const;
private:
    sf::FloatRect Area(float x,float y,float w,float h) const;
    sf::FloatRect Frame() const;
    sf::FloatRect Outline() const;
    void Turn(int step);
    bool m_open = false;
    float m_scale = 2.f;
    sf::Vector2f m_origin;
    std::unique_ptr<SpriteSheet> m_preview;
    CrouchBoxes m_boxes{};
    std::array<bool,8> m_detected{};
    int m_direction = 0;
    int m_edge = -1;
    std::string m_name, m_status;
};
