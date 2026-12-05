#include "GUI_ItemPreview.h"
#include "GUI_Manager.h"
#include <algorithm>
#include <cmath>

GUI_ItemPreview::GUI_ItemPreview(const std::string &name, GUI_Interface *owner)
    : GUI_Label(name, owner) { m_type = GUI_ElementType::ItemPreview; }

GUI_ItemPreview::~GUI_ItemPreview() { ReleaseTexture(m_texture); }

bool GUI_ItemPreview::SetImage(const std::string &texture) {
    if (texture != m_texture) {
        ReleaseTexture(m_texture);
        m_texture.clear();
        auto *textures = m_owner->GetGuiManager()->GetSharedContext()->m_textureManager;
        if (!texture.empty() && textures && textures->RequireResource(texture)) {
            m_texture = texture;
        }
    }
    ResetView();
    return HasImage();
}

void GUI_ItemPreview::Rotate(float degrees) {
    m_angle = std::fmod(m_angle + degrees, 360.f);
    SetRedraw(true);
}

void GUI_ItemPreview::Zoom(float amount) {
    m_zoom = std::clamp(m_zoom + amount, .5f, 2.f);
    SetRedraw(true);
}

void GUI_ItemPreview::ResetView() {
    m_angle = 0.f;
    m_zoom = 1.f;
    SetRedraw(true);
}

void GUI_ItemPreview::Draw(sf::RenderTarget *target) {
    const auto size = GetSize();
    const unsigned width = static_cast<unsigned>(std::max(1.f, size.x));
    const unsigned height = static_cast<unsigned>(std::max(1.f, size.y));
    if (m_surface.getSize() != sf::Vector2u(width, height)) {
        if (!m_surface.create(width, height)) { return; }
    }
    m_surface.clear(sf::Color(12, 12, 14));
    const float spacing = std::max(16.f, size.x / 14.f);
    sf::VertexArray grid(sf::Lines);
    const sf::Color gridColor(25, 25, 29);
    for (float x = 0; x < size.x; x += spacing) {
        grid.append(sf::Vertex({x, 0.f}, gridColor));
        grid.append(sf::Vertex({x, size.y}, gridColor));
    }
    for (float y = 0; y < size.y; y += spacing) {
        grid.append(sf::Vertex({0.f, y}, gridColor));
        grid.append(sf::Vertex({size.x, y}, gridColor));
    }
    m_surface.draw(grid);
    if (HasImage()) {
        auto *textures = m_owner->GetGuiManager()->GetSharedContext()->m_textureManager;
        const auto *texture = textures->GetResource(m_texture);
        if (texture && texture->getSize().x && texture->getSize().y) {
            sf::Sprite sprite(*texture);
            const auto dimensions = texture->getSize();
            const float fit = std::min(size.x * .65f / dimensions.x,
                                       size.y * .65f / dimensions.y);
            sprite.setOrigin(dimensions.x * .5f, dimensions.y * .5f);
            sprite.setPosition(size.x * .5f, size.y * .5f);
            sprite.setScale(fit * m_zoom, fit * m_zoom);
            sprite.setRotation(m_angle);
            m_surface.draw(sprite);
        }
    }
    m_surface.display();
    sf::Sprite image(m_surface.getTexture());
    image.setPosition(m_position);
    target->draw(image);
}
