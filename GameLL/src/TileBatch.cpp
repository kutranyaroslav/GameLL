#include "dev/Profiler.h"
#include "TileBatch.h"

#include <cstdlib>
#include <chrono>

void TileBatch::Add(const sf::Sprite &i_sprite) {
    const sf::Texture *texture = i_sprite.getTexture();
    if (!texture) { return; }

    auto *batch = &ForTexture(texture);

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
    batch->dirty = true;
    if (vertices.capacity() < vertices.size()+6) {
        vertices.reserve(std::max<std::size_t>(48, vertices.size()*2));
        GAMELL_PROFILE_COUNT(tileStorageGrowth, 1);
    }
    vertices.push_back(topLeft);
    vertices.push_back(bottomLeft);
    vertices.push_back(topRight);
    vertices.push_back(topRight);
    vertices.push_back(bottomLeft);
    vertices.push_back(bottomRight);
}

TileBatch::Batch &TileBatch::ForTexture(const sf::Texture *texture) {
    Batch *batch = nullptr;
    for (std::size_t i = 0; i < m_used; ++i) {
        if (m_batches[i].m_texture == texture) {
            batch = &m_batches[i];
            break;
        }
    }
    if (!batch) {
        if (m_used == m_batches.size()) {
            GAMELL_PROFILE_COUNT(tileStorageGrowth, m_batches.size() == m_batches.capacity());
            m_batches.emplace_back();
        }
        batch = &m_batches[m_used++];
        batch->m_texture = texture;
        batch->m_vertices.clear();
        batch->dirty = true;
    }

    return *batch;
}

void TileBatch::Append(const TileBatch &chunk) {
    for (std::size_t i = 0; i < chunk.m_used; ++i) {
        const auto &src = chunk.m_batches[i];
        auto &batch = ForTexture(src.m_texture);
        batch.dirty = true;
        auto &dst = batch.m_vertices;
        GAMELL_PROFILE_COUNT(tileStorageGrowth, dst.size()+src.m_vertices.size() > dst.capacity());
        dst.insert(dst.end(),src.m_vertices.begin(),src.m_vertices.end());
    }
}

void TileBatch::Draw(sf::RenderTarget &target, const sf::RenderStates &states) {
    Submit(target,states,false);
    Clear();
}

void TileBatch::DrawCached(sf::RenderTarget &i_target, const sf::RenderStates &i_states) {
    Submit(i_target,i_states,true);
}

void TileBatch::Submit(sf::RenderTarget &i_target, const sf::RenderStates &i_states, bool persistent) {
    GAMELL_PROFILE_SCOPE("TileBatch::Draw");
    m_lastDrawCalls = 0;
    for (std::size_t i = 0; i < m_used; ++i) {
        Batch &batch = m_batches[i];
        if (batch.m_vertices.empty()) { continue; }
        sf::RenderStates states = i_states;
        states.texture = batch.m_texture;
        const auto count = batch.m_vertices.size();
        // One persistent VBO per visible layer/texture, never one draw per chunk.
        // Small linked/dynamic batches use the client path without uploading.
        if (persistent && batch.dirty) {
            batch.dirty = false;
            if (count >= 96 && sf::VertexBuffer::isAvailable()) {
                GAMELL_PROFILE_SCOPE("Tiles / upload geometry");
                if (!batch.buffer) {
                    batch.buffer = std::make_unique<sf::VertexBuffer>(sf::Triangles, sf::VertexBuffer::Static);
                }
                if ((batch.buffer->getVertexCount() < count && !batch.buffer->create(count)) ||
                    !batch.buffer->update(batch.m_vertices.data(), count, 0)) {
                    batch.buffer.reset();
                } else { GAMELL_PROFILE_COUNT(tileUploads, 1); }
            } else { batch.buffer.reset(); }
        }
#ifdef TRACY_ENABLE
        const auto start = std::chrono::steady_clock::now();
#endif
        {
            GAMELL_PROFILE_SCOPE_VALUE("Tiles / submit", count);
            if (persistent && batch.buffer) { i_target.draw(*batch.buffer, 0, count, states); }
            else { i_target.draw(batch.m_vertices.data(), count, sf::Triangles, states); }
        }
        GAMELL_PROFILE_COUNT(tileSubmitMs, (std::chrono::duration<double,std::milli>(
            std::chrono::steady_clock::now()-start).count()));
        GAMELL_PROFILE_COUNT(tileVertices, count);
        GAMELL_PROFILE_COUNT(tileChanges, 1);
        ++m_lastDrawCalls;
        GAMELL_PROFILE_COUNT(tiles, batch.m_vertices.size()/6);
        GAMELL_PROFILE_COUNT(vertices, batch.m_vertices.size());
        GAMELL_PROFILE_COUNT(bindings, 1);
        GAMELL_PROFILE_COUNT(tileDraws, 1);
    }
}
