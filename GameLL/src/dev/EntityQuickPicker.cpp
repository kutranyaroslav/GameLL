#include "EntityQuickPicker.h"
#include "../SpriteSheet.h"
#include "../Map.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
void DrawBox(sf::RenderTarget& target, sf::FloatRect bounds, sf::Color color) {
    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition(bounds.left, bounds.top);
    shape.setFillColor(color);
    target.draw(shape);
}
void DrawLabel(sf::RenderTarget& target, const sf::Font& font, const std::string& text,
               sf::FloatRect bounds, float scale) {
    sf::Text label(text, font, std::max(9u, static_cast<unsigned>(15.f * scale)));
    const auto box = label.getLocalBounds();
    label.setOrigin(box.left + box.width / 2, box.top + box.height / 2);
    label.setPosition(bounds.left + bounds.width / 2, bounds.top + bounds.height / 2);
    target.draw(label);
}
}
EntityQuickPicker::EntityQuickPicker() = default;
EntityQuickPicker::~EntityQuickPicker() = default;

void EntityQuickPicker::Open(Map& map, TextureManager& textures, sf::FloatRect viewport,
                            sf::Vector2f click, std::optional<sf::Vector2f> worldPosition, unsigned layer, float uiScale) {
    Close();
    if (viewport.width <= 0 || viewport.height <= 0) { return; }
    const auto dir = std::filesystem::path(Utils::GetWorkingDirectory()) / "Assets" / "Entities";
    std::error_code error;
    std::vector<std::string> names;
    for (std::filesystem::directory_iterator it(dir, error), end; !error && it != end; it.increment(error)) {
        const auto& path = it->path();
        const std::string name = path.stem().string();
        if (path.extension() == ".entity" && !name.empty() && name.front() != '.' &&
            !(name == "PLAYER" && map.GetPlayerId() >= 0)) {
            names.push_back(name);
        }
    }
    std::sort(names.begin(), names.end());
    for (const auto& name : names) {
        std::ifstream file(dir / (name + ".entity"));
        std::string line, sheetName;
        bool hasPosition = false;
        EntityState pose = EntityState::Idle;
        while (std::getline(file, line)) {
            std::istringstream fields(line);
            std::string tag;
            unsigned id;
            if (!(fields >> tag >> id) || tag != "Component") { continue; }
            switch (static_cast<Component>(id)) {
            case Component::Position: hasPosition = true; break;
            case Component::SpriteSheet: fields >> sheetName; break;
            case Component::State: {
                int state;
                if (fields >> state && state == static_cast<int>(EntityState::Idle_Crouch)) {
                    pose = EntityState::Idle_Crouch;
                }
                break;
            }
            default: break;
            }
        }
        if (!hasPosition) { continue; }
        Entry entry{name, nullptr};
        if (!sheetName.empty()) {
            auto preview = std::make_unique<SpriteSheet>(&textures);
            if (preview->LoadSheet("Assets/SpriteSheets/" + sheetName + ".sheet", &pose)) {
                entry.sheet = std::move(preview);
            }
        }
        m_entries.push_back(std::move(entry));
    }
    if (m_entries.empty()) { return; }
    m_map = &map;
    m_worldPosition = worldPosition;
    m_layer = layer;
    m_scale = std::min({std::max(0.75f, uiScale), viewport.width / 310.f, viewport.height / 230.f});
    m_panel.width = 310.f * m_scale;
    m_panel.height = 230.f * m_scale;
    m_panel.left = std::clamp(click.x, viewport.left, viewport.left + std::max(0.f, viewport.width - m_panel.width));
    m_panel.top = std::clamp(click.y, viewport.top, viewport.top + std::max(0.f, viewport.height - m_panel.height));
}

void EntityQuickPicker::Close() {
    m_map = nullptr;
    m_entries.clear();
    m_selectedName.clear();
    m_first = 0;
}

sf::FloatRect EntityQuickPicker::Cell(int slot) const {
    return {m_panel.left + (7.f + (slot % 3) * 100.f) * m_scale,
            m_panel.top + (34.f + (slot / 3) * 80.f) * m_scale, 96.f * m_scale, 76.f * m_scale};
}

sf::FloatRect EntityQuickPicker::PageButton(bool next) const {
    return {m_panel.left + (next ? 240.f : 6.f) * m_scale,
            m_panel.top + 196.f * m_scale, 64.f * m_scale, 29.f * m_scale};
}

int EntityQuickPicker::Click(sf::Vector2f point, sf::Vector2f worldPoint) {
    int placedId = -1;
    if (!IsOpen()) { return placedId; }
    if (!m_selectedName.empty()) {
        if (m_map->PlaceEditorEntity(m_selectedName, worldPoint, m_layer, &placedId)) { Close(); }
        return placedId;
    }
    for (int slot = 0; slot < PageSize && m_first + slot < static_cast<int>(m_entries.size()); ++slot) {
        if (Cell(slot).contains(point)) {
            const auto& name = m_entries[m_first + slot].name;
            if (!m_worldPosition) {
                m_selectedName = name;
                m_entries.clear();
            } else if (m_map->PlaceEditorEntity(name, *m_worldPosition, m_layer, &placedId)) {
                Close();
            }
            return placedId;
        }
    }
    if (!m_panel.contains(point)) { Close(); return placedId; }
    if (m_first > 0 && PageButton(false).contains(point)) { m_first -= PageSize; }
    else if (m_first + PageSize < static_cast<int>(m_entries.size()) && PageButton(true).contains(point)) {
        m_first += PageSize;
    }
    return placedId;
}

void EntityQuickPicker::Update(float seconds) {
    for (int i = m_first; i < m_first + PageSize && i < static_cast<int>(m_entries.size()); ++i) {
        if (m_entries[i].sheet) { m_entries[i].sheet->Update(sf::seconds(seconds)); }
    }
}

void EntityQuickPicker::Draw(sf::RenderTarget& target, const sf::Font& font, sf::Vector2f mouse) const {
    if (!IsOpen()) { return; }
    if (!m_selectedName.empty()) {
        const sf::FloatRect hint(m_panel.left, m_panel.top, m_panel.width, 29.f * m_scale);
        DrawBox(target, hint, {52, 103, 146});
        DrawLabel(target, font, "Click map to place " + m_selectedName, hint, m_scale);
        return;
    }
    DrawBox(target, m_panel, {29, 33, 42});
    const sf::FloatRect title(m_panel.left, m_panel.top, m_panel.width, 29.f * m_scale);
    DrawBox(target, title, {52, 103, 146});
    DrawLabel(target, font, "Place entity  /  Layer " + std::to_string(m_layer), title, m_scale);
    for (int slot = 0; slot < PageSize && m_first + slot < static_cast<int>(m_entries.size()); ++slot) {
        const auto bounds = Cell(slot);
        DrawBox(target, bounds, bounds.contains(mouse) ? sf::Color(60, 102, 148) : sf::Color(55, 61, 73));
        const auto& entry = m_entries[m_first + slot];
        if (entry.sheet) {
            sf::Sprite sprite = *entry.sheet->GetSprite();
            const auto box = sprite.getLocalBounds();
            if (box.width > 0.f && box.height > 0.f) {
                sprite.setOrigin(box.width / 2.f, box.height / 2.f);
                const float zoom = std::min(bounds.width / box.width, (bounds.height - 17.f * m_scale) / box.height);
                sprite.setScale(zoom, zoom);
                sprite.setPosition(bounds.left + bounds.width / 2.f, bounds.top + 28.f * m_scale);
                target.draw(sprite);
            }
        }
        DrawLabel(target, font, entry.name, {bounds.left, bounds.top + 53.f * m_scale, bounds.width, 21.f * m_scale}, m_scale);
    }
    if (m_first > 0) { DrawLabel(target, font, "< Prev", PageButton(false), m_scale); }
    if (m_first + PageSize < static_cast<int>(m_entries.size())) {
        DrawLabel(target, font, "Next >", PageButton(true), m_scale);
    }
    DrawLabel(target, font, std::to_string(m_first / PageSize + 1) + " / " +
              std::to_string((m_entries.size() + PageSize - 1) / PageSize),
              {m_panel.left, PageButton(false).top, m_panel.width, PageButton(false).height}, m_scale);
}
