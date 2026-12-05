#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class SpriteSheet;
class TextureManager;
class Map;

// UI previews own their animation clocks; browsing never spawns a game entity.
class EntityQuickPicker {
public:
    EntityQuickPicker();
    ~EntityQuickPicker();
    void Open(Map& map, TextureManager& textures, sf::FloatRect viewport,
              sf::Vector2f click, std::optional<sf::Vector2f> worldPosition, unsigned layer, float uiScale);
    bool IsOpen() const { return m_map != nullptr; }
    void Close();
    // Returns the newly placed entity, or -1 when a click only changes the palette.
    int Click(sf::Vector2f point, sf::Vector2f worldPoint);
    void Update(float seconds);
    void Draw(sf::RenderTarget& target, const sf::Font& font, sf::Vector2f mouse) const;

private:
    struct Entry {
        std::string name;
        std::unique_ptr<SpriteSheet> sheet;
    };
    static constexpr int PageSize = 6;
    sf::FloatRect Cell(int slot) const;
    sf::FloatRect PageButton(bool next) const;
    std::vector<Entry> m_entries;
    Map* m_map = nullptr;
    std::optional<sf::Vector2f> m_worldPosition;
    std::string m_selectedName;
    unsigned m_layer = 0;
    sf::FloatRect m_panel;
    float m_scale = 1.f;
    int m_first = 0;
};
