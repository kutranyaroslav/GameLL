#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

// Collects sprites and draws them with one draw call per texture instead of one
// per sprite. Sprites that share a texture are drawn in the order they were
// added; batches for different textures are drawn in the order their texture
// first appeared. Use it only for sprites that do not overlap across textures
// (map tiles on one layer), since that is the only ordering it changes.
class TileBatch {
public:
    void Add(const sf::Sprite &i_sprite);

    void Draw(sf::RenderTarget &i_target, const sf::RenderStates &i_states = sf::RenderStates::Default);

    // Draw calls the last Draw issued; for tests and profiling.
    std::size_t GetLastDrawCalls() const { return m_lastDrawCalls; }

private:
    struct Batch {
        const sf::Texture *m_texture = nullptr;
        std::vector<sf::Vertex> m_vertices;
    };

    std::vector<Batch> m_batches; // kept between frames so vertex storage is reused
    std::size_t m_used = 0;
    std::size_t m_lastDrawCalls = 0;
};
