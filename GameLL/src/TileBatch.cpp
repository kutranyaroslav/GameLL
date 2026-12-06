#include "TileBatch.h"

#include <cstdlib>

void TileBatch::Add(const sf::Sprite &i_sprite) {
    const sf::Texture *texture = i_sprite.getTexture();
    if (!texture) { return; }

    Batch *batch = nullptr;
    for (std::size_t i = 0; i < m_used; ++i) {
        if (m_batches[i].m_texture == texture) {
            batch = &m_batches[i];
            break;
        }
    }
    if (!batch) {
        if (m_used == m_batches.size()) { m_batches.emplace_back(); }
        batch = &m_batches[m_used++];
        batch->m_texture = texture;
        batch->m_vertices.clear();
    }

    const sf::IntRect rect = i_sprite.getTextureRect();
    const sf::Transform &transform = i_sprite.getTransform();
    const sf::Color color = i_sprite.getColor();
    const float width = static_cast<float>(std::abs(rect.width));
    const float height = static_cast<float>(std::abs(rect.height));
    const float left = static_cast<float>(rect.left);
    const float top = static_cast<float>(rect.top);
    const float right = left + static_cast<float>(rect.width);
    const float bottom = top + static_cast<float>(rect.height);

    // Same corners and texture coordinates as sf::Sprite, as two triangles.
    const sf::Vertex topLeft(transform.transformPoint(0.f, 0.f), color, {left, top});
    const sf::Vertex bottomLeft(transform.transformPoint(0.f, height), color, {left, bottom});
    const sf::Vertex topRight(transform.transformPoint(width, 0.f), color, {right, top});
    const sf::Vertex bottomRight(transform.transformPoint(width, height), color, {right, bottom});
    auto &vertices = batch->m_vertices;
    vertices.push_back(topLeft);
    vertices.push_back(bottomLeft);
    vertices.push_back(topRight);
    vertices.push_back(topRight);
    vertices.push_back(bottomLeft);
    vertices.push_back(bottomRight);
}

void TileBatch::Draw(sf::RenderTarget &i_target, const sf::RenderStates &i_states) {
    m_lastDrawCalls = 0;
    for (std::size_t i = 0; i < m_used; ++i) {
        Batch &batch = m_batches[i];
        if (batch.m_vertices.empty()) { continue; }
        sf::RenderStates states = i_states;
        states.texture = batch.m_texture;
        i_target.draw(batch.m_vertices.data(), batch.m_vertices.size(), sf::Triangles, states);
        ++m_lastDrawCalls;
        batch.m_vertices.clear();
    }
    m_used = 0;
}
