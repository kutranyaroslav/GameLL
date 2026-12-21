#include "dev/Profiler.h"
#include "State_FieldTerminal.h"
#include "World.h"
#include "C_Inventory.h"
#include "ItemManager.h"
#include "InventoryManager.h"
#include "GUI_Manager.h"
#include "GUI_Interface.h"
#include "GUI_Droplist.h"
#include <algorithm>
#include <sstream>

#include "C_Interactable.h"

namespace {
    constexpr const char *ItemActionInterfaceName = "InventoryActionInterface";
    constexpr const char *ItemActionDropdownName = "InventoryActionDropdown";
    constexpr const char *ItemActionCallbackName = "InventoryActionSelected";

    // SIGNALIS-inspired CRT palette: blackened burgundy, oxide red, and aged ivory.
    const sf::Color kPanel(20, 8, 10, 252);
    const sf::Color kInset(31, 12, 15, 255);
    const sf::Color kFrame(112, 43, 48, 255);
    const sf::Color kAmber(218, 197, 174, 255);
    const sf::Color kAlert(230, 48, 55, 255);
    const sf::Color kText(237, 228, 213, 255);
    const sf::Color kMuted(157, 130, 128, 255);

    struct InventoryLayout {
        unsigned columns = static_cast<unsigned>(INVENTORY_GRID_COLUMNS);
        float listX = 0.f;
        float gridTop = 0.f;
        float cellSize = 0.f;
        float gap = 0.f;
        sf::FloatRect details;
    };

    InventoryLayout MakeInventoryLayout(const sf::FloatRect &content, float uiScale, std::size_t count) {
        InventoryLayout layout;
        layout.gap = 10.f * uiScale;
        layout.listX = content.left + 18.f * uiScale;
        layout.gridTop = content.top + 59.f * uiScale;
        const float listRight = content.left + content.width * .59f;
        const float listWidth = listRight - layout.listX;
        const std::size_t rows = std::max<std::size_t>(1, (count + layout.columns - 1) / layout.columns);
        const float availableHeight = std::max(48.f,
                                               content.top + content.height - layout.gridTop - 12.f * uiScale);
        const float widthCellSize = (listWidth - layout.gap * (layout.columns - 1)) /
                                    static_cast<float>(layout.columns);
        const float heightCellSize = (availableHeight - layout.gap * static_cast<float>(rows - 1)) /
                                     static_cast<float>(rows);
        layout.cellSize = std::max(1.f, std::min(widthCellSize, heightCellSize));
        const float detailsLeft = content.left + content.width * .62f;
        layout.details = sf::FloatRect(detailsLeft, layout.gridTop,
                                       content.left + content.width * .98f - detailsLeft, availableHeight);
        return layout;
    }

    sf::FloatRect ArrangeButtonBounds(const sf::FloatRect &content, float uiScale) {
        return sf::FloatRect(content.left + content.width * .36f,
                             content.top + 9.f * uiScale, content.width * .22f, 34.f * uiScale);
    }

    const char *CategoryName(Items::ItemCategory category) {
        switch (category) {
            case Items::Consumable: return "CONSUMABLE";
            case Items::Ammo: return "AMMUNITION";
            case Items::Weapon: return "WEAPON";
            case Items::KeyItem: return "KEY ITEM";
            default: return "UNKNOWN CLASS";
        }
    }
}

State_FieldTerminal::State_FieldTerminal(StateManager *i_stateManager)
    : BaseState(i_stateManager) {
}

void State_FieldTerminal::onCreate() {
    m_state = StateType::FieldTerminal;
    SetTransparent(true);
    m_view = m_stateManager->GetSharedContext()->m_wind->GetUIView();
    FontManager *fonts = m_stateManager->GetSharedContext()->m_fontManager;
    if (fonts && fonts->RequireResource("Main")) { m_font = fonts->GetResource("Main"); }
    EventManager *events = m_stateManager->GetSharedContext()->m_eventManager;
    events->AddCallback(m_state, "Key_Escape", &State_FieldTerminal::Close, this);
    events->AddCallback(m_state, "Key_Left", &State_FieldTerminal::PreviousPage, this);
    events->AddCallback(m_state, "Key_Right", &State_FieldTerminal::NextPage, this);
    events->AddCallback(m_state, "Key_1", &State_FieldTerminal::SelectInventory, this);
    events->AddCallback(m_state, "Key_2", &State_FieldTerminal::SelectMap, this);
    events->AddCallback(m_state, "Key_3", &State_FieldTerminal::SelectNotes, this);
    events->AddCallback(m_state, "Key_Up", &State_FieldTerminal::ScrollNotesUp, this);
    events->AddCallback(m_state, "Key_Down", &State_FieldTerminal::ScrollNotesDown, this);
    Binding *enter = new Binding("FieldTerminal_Enter");
    enter->BindEvent(EventType::KeyDown, EventInfo(sf::Keyboard::Return));
    if (events->AddBinding(enter)) {
        events->AddCallback(m_state, "FieldTerminal_Enter", &State_FieldTerminal::OpenItemActions, this);
        m_dynamicBindings.push_back("FieldTerminal_Enter");
    } else { delete enter; }
    Binding *click = new Binding("FieldTerminal_Click");
    click->BindEvent(EventType::MButtonDown, EventInfo(sf::Mouse::Left));
    if (events->AddBinding(click)) {
        events->AddCallback(m_state, "FieldTerminal_Click", &State_FieldTerminal::HandleClick, this);
        m_dynamicBindings.push_back("FieldTerminal_Click");
    } else { delete click; }
    Binding *release = new Binding("FieldTerminal_Release");
    release->BindEvent(EventType::MButtonUp, EventInfo(sf::Mouse::Left));
    if (events->AddBinding(release)) {
        events->AddCallback(m_state, "FieldTerminal_Release", &State_FieldTerminal::HandleRelease, this);
        m_dynamicBindings.push_back("FieldTerminal_Release");
    } else { delete release; }
    Binding *dropText = new Binding("FieldTerminal_DropText");
    dropText->BindEvent(EventType::TextEntered);
    if (events->AddBinding(dropText)) {
        events->AddCallback(m_state, "FieldTerminal_DropText", &State_FieldTerminal::HandleDropTextEntered, this);
        m_dynamicBindings.push_back("FieldTerminal_DropText");
    } else { delete dropText; }
    Binding *dropBackspace = new Binding("FieldTerminal_DropBackspace");
    dropBackspace->BindEvent(EventType::KeyDown, EventInfo(sf::Keyboard::BackSpace));
    if (events->AddBinding(dropBackspace)) {
        events->AddCallback(m_state, "FieldTerminal_DropBackspace", &State_FieldTerminal::HandleDropBackspace, this);
        m_dynamicBindings.push_back("FieldTerminal_DropBackspace");
    } else { delete dropBackspace; }
    SetupItemActionDropdown();
    OnResize(m_stateManager->GetSharedContext()->m_wind->GetWindowSize());
}

void State_FieldTerminal::onDestroy() {
    EventManager *events = m_stateManager->GetSharedContext()->m_eventManager;
    for (const char *name: {"Key_Escape", "Key_Left", "Key_Right", "Key_1", "Key_2", "Key_3", "Key_Up", "Key_Down"}) {
        events->RemoveCallback(m_state, name);
    }
    for (const std::string &binding: m_dynamicBindings) {
        events->RemoveCallback(m_state, binding);
        events->RemoveBinding(binding);
    }
    FontManager *fonts = m_stateManager->GetSharedContext()->m_fontManager;
    if (fonts && m_font) { fonts->ReleaseResource("Main"); }
    m_font = nullptr;
}

void State_FieldTerminal::Activate() {
}

void State_FieldTerminal::Deactivate() {
}

void State_FieldTerminal::Update(const sf::Time &) {
}

void State_FieldTerminal::Draw() {
}

void State_FieldTerminal::OnResize(const sf::Vector2u &size) {
    const float width = std::max(1.f, static_cast<float>(size.x));
    const float height = std::max(1.f, static_cast<float>(size.y));
    const float panelWidth = std::max(1.f, std::min(width - 20.f, std::max(520.f, width * 0.96f)));
    const float panelHeight = std::max(1.f, std::min(height - 20.f, std::max(360.f, height * 0.96f)));
    m_panel = sf::FloatRect((width - panelWidth) * .5f, (height - panelHeight) * .5f,
                            panelWidth, panelHeight);
    GUI_Manager *gui = m_stateManager->GetSharedContext()->m_guiManager;
    if (gui)
        if (GUI_Interface *iface = gui->GetInterface(m_state, ItemActionInterfaceName)) {
            iface->SetPosition({0.f, 0.f});
            iface->SetSize({width, height});
        }
}

void State_FieldTerminal::DrawText(sf::RenderWindow *window, const std::string &value,
                                   unsigned int size, const sf::Color &color, const sf::Vector2f &position) const {
    if (!m_font) { return; }
    sf::Text text;
    text.setFont(*m_font);
    text.setCharacterSize(size);
    text.setFillColor(color);
    text.setString(value);
    text.setPosition(position);
    window->draw(text);
}

void State_FieldTerminal::DrawWrappedText(sf::RenderWindow *window, const std::string &value,
                                          unsigned int size, const sf::Color &color, const sf::Vector2f &position,
                                          float maxWidth) const {
    if (!m_font || value.empty() || maxWidth <= 0.f) { return; }
    std::stringstream words(value);
    std::string word;
    std::string line;
    float y = position.y;
    while (words >> word) {
        const std::string candidate = line.empty() ? word : line + " " + word;
        sf::Text measure(candidate, *m_font, size);
        if (!line.empty() && measure.getLocalBounds().width > maxWidth) {
            DrawText(window, line, size, color, {position.x, y});
            y += static_cast<float>(size) * 1.45f;
            line = word;
        } else {
            line = candidate;
        }
    }
    if (!line.empty()) { DrawText(window, line, size, color, {position.x, y}); }
}

void State_FieldTerminal::DrawPanel(sf::RenderWindow *window, const sf::FloatRect &bounds) const {
    sf::RectangleShape panel(sf::Vector2f(bounds.width, bounds.height));
    panel.setPosition(bounds.left, bounds.top);
    panel.setFillColor(kPanel);
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(kFrame);
    window->draw(panel);
}

void State_FieldTerminal::DrawOverlay() {
    GAMELL_PROFILE_SCOPE("State_FieldTerminal::DrawOverlay");
    SharedContext *context = m_stateManager->GetSharedContext();
    Window *wind = context->m_wind;
    sf::RenderWindow *window = wind->GetRenderWindow();
    const sf::View &uiView = *wind->GetUIView();
    window->setView(uiView);
    const sf::Vector2u size = wind->GetWindowSize();
    const float w = static_cast<float>(size.x), h = static_cast<float>(size.y);
    const float uiScale = std::max(.78f, std::min(1.45f, std::min(w / 1100.f, h / 650.f)));
    sf::RectangleShape dim(sf::Vector2f(w, h));
    dim.setFillColor(sf::Color(8, 0, 2, 232));
    window->draw(dim);
    DrawPanel(window, m_panel);
    const float pad = std::max(16.f, std::min(34.f, m_panel.width * .022f));
    const float headerY = m_panel.top + 15.f * uiScale;
    DrawText(window, "LSTR // FIELD TERMINAL", static_cast<unsigned int>(23.f * uiScale), kText,
             {m_panel.left + pad, headerY});
    DrawText(window, "SECURE ARCHIVE  /  CONNECTION LOST", static_cast<unsigned int>(14.f * uiScale), kAlert,
             {m_panel.left + pad, headerY + 33.f * uiScale});
    DrawText(window, "UNIT 512  //  LOCAL STORAGE", static_cast<unsigned int>(13.f * uiScale), kMuted,
             {m_panel.left + m_panel.width - pad - 230.f * uiScale, headerY + 5.f * uiScale});
    sf::RectangleShape headerRule({m_panel.width - pad * 2.f, 2.f * uiScale});
    headerRule.setPosition(m_panel.left + pad, headerY + 59.f * uiScale);
    headerRule.setFillColor(kAlert);
    window->draw(headerRule);

    const float tabY = headerY + 72.f * uiScale;
    const float tabHeight = 48.f * uiScale;
    const float arrowW = 34.f * uiScale;
    const float tabW = (m_panel.width - 2.f * pad - 2.f * arrowW) / 3.f;
    const char *tabs[] = {"01   PERSONNEL", "02   SECTOR MAP", "03   DOCUMENTS"};
    for (int side = 0; side < 2; ++side) {
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, {side == 0 ? 8.f : 0.f, 0.f});
        arrow.setPoint(1, {side == 0 ? 0.f : 8.f, 8.f});
        arrow.setPoint(2, {side == 0 ? 8.f : 0.f, 16.f});
        arrow.setFillColor(kAmber);
        arrow.setPosition({
            m_panel.left + pad + (side == 0 ? 2.f : arrowW - 10.f) * uiScale,
            tabY + (tabHeight - 16.f * uiScale) * .5f
        });
        arrow.setScale(uiScale, uiScale);
        window->draw(arrow);
    }
    for (int i = 0; i < 3; ++i) {
        sf::FloatRect tab(m_panel.left + pad + arrowW + i * tabW, tabY, tabW - 5.f, tabHeight);
        sf::RectangleShape shape({tab.width, tab.height});
        shape.setPosition(tab.left, tab.top);
        shape.setFillColor(i == m_page ? sf::Color(92, 20, 27, 255) : kInset);
        shape.setOutlineThickness(1.f);
        shape.setOutlineColor(i == m_page ? kAlert : kFrame);
        window->draw(shape);
        DrawText(window, tabs[i], static_cast<unsigned int>(17.f * uiScale), i == m_page ? kText : kMuted,
                 {tab.left + 14.f * uiScale, tab.top + 11.f * uiScale});
    }

    const float contentTop = tabY + tabHeight + 10.f * uiScale;
    const float footerY = m_panel.top + m_panel.height - 38.f * uiScale;
    const float contentHeight = std::max(80.f, footerY - contentTop - 8.f * uiScale);
    sf::FloatRect content(m_panel.left + pad, contentTop, m_panel.width - pad * 2.f, contentHeight);
    DrawPanel(window, content);
    const float x = content.left + 22.f * uiScale;
    const float y = content.top + 16.f * uiScale;

    if (m_page == 0) {
        int playerId = m_stateManager->GetSharedContext()->m_world->GetCurrentMap()->GetPlayerId();
        C_Inventory *inventory = m_stateManager->GetSharedContext()
                ->m_entityManager->GetComponent<C_Inventory>(playerId, Component::Inventory);
        if (!inventory) { return; }
        const std::size_t count = inventory->GetSlotCount();
        const InventoryLayout layout = MakeInventoryLayout(content, uiScale, count);
        std::size_t detailIndex = m_selectedInventorySlot;
        const InventorySlot *selectedAtDetail = inventory->GetSlot(detailIndex);
        if (selectedAtDetail && selectedAtDetail->m_isContinuation) {
            detailIndex = selectedAtDetail->m_parentIndex;
        }
        const InventorySlot *selectedSlot = detailIndex < count ? inventory->GetSlot(detailIndex) : nullptr;
        DrawText(window, "FIELD KIT  //  " + std::to_string(count) + " STORAGE CELLS",
                 static_cast<unsigned int>(17.f * uiScale), kAmber, {x, y});
        const sf::FloatRect arrangeBounds = ArrangeButtonBounds(content, uiScale);
        sf::RectangleShape arrangeButton({arrangeBounds.width, arrangeBounds.height});
        arrangeButton.setPosition(arrangeBounds.left, arrangeBounds.top);
        arrangeButton.setFillColor(kInset);
        arrangeButton.setOutlineThickness(1.f);
        arrangeButton.setOutlineColor(kAmber);
        window->draw(arrangeButton);
        DrawText(window, "AUTO-ARRANGE", static_cast<unsigned int>(13.f * uiScale), kText,
                 {arrangeBounds.left + 12.f * uiScale, arrangeBounds.top + 8.f * uiScale});
        for (std::size_t i = 0; i < count; ++i) {
            const InventorySlot *slot = inventory->GetSlot(i);
            if (slot && slot->m_isContinuation) { continue; }
            const unsigned col = static_cast<unsigned>(i % layout.columns);
            const unsigned row = static_cast<unsigned>(i / layout.columns);
            const float cellX = layout.listX + col * (layout.cellSize + layout.gap);
            const float cellY = layout.gridTop + row * (layout.cellSize + layout.gap);
            if (cellY + layout.cellSize > content.top + content.height - 8.f * uiScale) { break; }
            const bool continuation = slot && slot->m_isContinuation;
            const Items::ItemDef *def = slot && !slot->isEmpty() && context->m_itemManager
                                            ? context->m_itemManager->GetItemDef(slot->m_itemId)
                                            : nullptr;
            const unsigned int itemWidth = def
                                               ? std::max(1u,
                                                          std::min(static_cast<unsigned int>(INVENTORY_GRID_COLUMNS),
                                                                   def->m_slotWidth))
                                               : 1u;
            const float drawnWidth = layout.cellSize * itemWidth + layout.gap * (itemWidth - 1);
            sf::RectangleShape cell({drawnWidth, layout.cellSize});
            cell.setPosition(cellX, cellY);
            const bool selected = i == detailIndex || (continuation && slot->m_parentIndex == detailIndex);
            cell.setFillColor(selected ? sf::Color(49, 17, 21, 255) : sf::Color(17, 9, 11, 255));
            if (slot && !slot->isEmpty() && !continuation) {
                std::string icon = inventory->GetIcon(slot->m_itemId);
                if (icon != "") {
                    context->m_textureManager->RequireResource(icon);
                    cell.setTexture(context->m_textureManager->GetResource(icon));
                }
            }

            cell.setOutlineThickness(1.f);
            cell.setOutlineColor(selected ? kAlert : (slot && !slot->isEmpty() ? kAmber : kFrame));
            window->draw(cell);
            if (slot && !slot->isEmpty() && !continuation) {
                DrawText(window, def ? def->m_name : "UNKNOWN ITEM", static_cast<unsigned int>(16.f * uiScale), kText,
                         {cellX + 10.f * uiScale, cellY + 9.f * uiScale});
                DrawText(window, "CELL " + std::to_string(i + 1) + "  /  QTY " + std::to_string(slot->m_amount),
                         static_cast<unsigned int>(12.f * uiScale), kAlert,
                         {cellX + 10.f * uiScale, cellY + layout.cellSize - 24.f * uiScale});
            } else if (!continuation) {
                DrawText(window, "EMPTY CELL", static_cast<unsigned int>(13.f * uiScale), kMuted,
                         {cellX + 10.f * uiScale, cellY + 10.f * uiScale});
            }
        }

        sf::RectangleShape detailPanel({layout.details.width, layout.details.height});
        detailPanel.setPosition(layout.details.left, layout.details.top);
        detailPanel.setFillColor(kInset);
        detailPanel.setOutlineThickness(1.f);
        detailPanel.setOutlineColor(kFrame);
        window->draw(detailPanel);
        DrawText(window, "SELECTED ITEM // READOUT", static_cast<unsigned int>(14.f * uiScale), kAlert,
                 {layout.details.left + 14.f * uiScale, layout.details.top + 12.f * uiScale});
        if (selectedSlot) {
            const Items::ItemDef *def = context->m_itemManager
                                            ? context->m_itemManager->GetItemDef(selectedSlot->m_itemId)
                                            : nullptr;
            const std::string icon = inventory->GetIcon(selectedSlot->m_itemId);
            const float iconSize = std::min(132.f * uiScale, layout.details.width - 36.f * uiScale);
            if (!icon.empty() && context->m_textureManager && context->m_textureManager->RequireResource(icon)) {
                if (sf::Texture *texture = context->m_textureManager->GetResource(icon)) {
                    sf::Sprite sprite(*texture);
                    const sf::Vector2u textureSize = texture->getSize();
                    const float scale = iconSize / static_cast<float>(std::max(textureSize.x, textureSize.y));
                    sprite.setScale(scale, scale);
                    const sf::FloatRect iconBounds = sprite.getGlobalBounds();
                    sprite.setPosition(layout.details.left + (layout.details.width - iconBounds.width) * .5f,
                                       layout.details.top + 42.f * uiScale);
                    window->draw(sprite);
                }
            }
            const float textY = layout.details.top + 52.f * uiScale + iconSize;
            DrawText(window, def ? def->m_name : "UNKNOWN ITEM", static_cast<unsigned int>(22.f * uiScale), kText,
                     {layout.details.left + 16.f * uiScale, textY});
            DrawText(window, def ? CategoryName(def->m_category) : "UNKNOWN CLASS",
                     static_cast<unsigned int>(13.f * uiScale), kAmber,
                     {layout.details.left + 16.f * uiScale, textY + 34.f * uiScale});
            DrawText(window, "QUANTITY  " + std::to_string(selectedSlot->m_amount),
                     static_cast<unsigned int>(14.f * uiScale), kAlert,
                     {layout.details.left + 16.f * uiScale, textY + 58.f * uiScale});
            DrawWrappedText(window,
                            def && !def->m_description.empty()
                                ? def->m_description
                                : "NO DESCRIPTION DATA // ADD A QUOTED DESCRIPTION TO THE ITEM DEFINITION",
                            static_cast<unsigned int>(15.f * uiScale), kMuted,
                            {layout.details.left + 16.f * uiScale, textY + 92.f * uiScale},
                            layout.details.width - 32.f * uiScale);
        } else {
            DrawText(window, "NO ITEM SELECTED", static_cast<unsigned int>(18.f * uiScale), kMuted,
                     {layout.details.left + 16.f * uiScale, layout.details.top + 60.f * uiScale});
        }
        if (!m_inventoryNotice.empty()) {
            DrawWrappedText(window, m_inventoryNotice, static_cast<unsigned int>(13.f * uiScale), kAlert,
                            {
                                layout.details.left + 16.f * uiScale,
                                layout.details.top + layout.details.height - 50.f * uiScale
                            },
                            layout.details.width - 32.f * uiScale);
        }
    } else if (m_page == 1) {
        Map *map = context->m_world ? context->m_world->GetCurrentMap() : nullptr;
        DrawText(window, map ? "SECTOR  " + map->GetMapName() : "NO MAP DATA",
                 static_cast<unsigned int>(19.f * uiScale), kAmber, {x, y});
        if (map) {
            const sf::Vector2u mapSize = map->GetMapSize();
            DrawText(window, "GRID  " + std::to_string(mapSize.x) + " x " + std::to_string(mapSize.y),
                     static_cast<unsigned int>(14.f * uiScale), kMuted, {x, y + 29.f * uiScale});
            const sf::FloatRect mapArea(content.left + 22.f * uiScale, y + 58.f * uiScale,
                                        content.width - 44.f * uiScale, content.height - 76.f * uiScale);
            const float worldW = std::max(1u, mapSize.x) * static_cast<float>(Sheet::Tile_Size);
            const float worldH = std::max(1u, mapSize.y) * static_cast<float>(Sheet::Tile_Size);
            sf::View mapView(sf::FloatRect(0.f, 0.f, worldW, worldH));
            mapView.setViewport(sf::FloatRect(mapArea.left / w, mapArea.top / h,
                                              mapArea.width / w, mapArea.height / h));
            window->setView(mapView);
            for (unsigned int layer = 0; layer < Sheet::Num_Layers; ++layer) {
                map->Draw(*window, mapView, layer);
            }
            window->setView(uiView);
            sf::RectangleShape border({mapArea.width, mapArea.height});
            border.setPosition(mapArea.left, mapArea.top);
            border.setFillColor(sf::Color::Transparent);
            border.setOutlineThickness(1.f);
            border.setOutlineColor(kAmber);
            window->draw(border);
        }
    } else {
        DrawText(window, "RECOVERED DOCUMENTS", static_cast<unsigned int>(19.f * uiScale), kAmber, {x, y});
        const auto &notes = context->m_readNotes;
        if (notes.empty()) {
            DrawText(window, "NO RECORDS RECOVERED", static_cast<unsigned int>(20.f * uiScale), kAlert,
                     {x, y + 58.f * uiScale});
            DrawText(window, "Read documents in the environment to archive them here.",
                     static_cast<unsigned int>(16.f * uiScale), kMuted, {x, y + 94.f * uiScale});
        } else {
            const float lineHeight = 42.f * uiScale;
            const std::size_t visible = std::max<std::size_t>(1,
                                                              static_cast<std::size_t>(
                                                                  (content.height - 70.f * uiScale) / lineHeight));
            m_noteOffset = std::min(m_noteOffset, notes.size() > visible ? notes.size() - visible : 0);
            for (std::size_t row = 0; row < visible && m_noteOffset + row < notes.size(); ++row) {
                const std::size_t index = m_noteOffset + row;
                sf::RectangleShape noteRow({content.width - 44.f * uiScale, lineHeight - 4.f * uiScale});
                noteRow.setPosition(x, y + 44.f * uiScale + row * lineHeight);
                noteRow.setFillColor(row % 2 == 0 ? kInset : sf::Color(24, 9, 12, 255));
                window->draw(noteRow);
                DrawText(window, "RECORD " + std::to_string(index + 1), static_cast<unsigned int>(14.f * uiScale),
                         kAlert,
                         {x + 12.f * uiScale, y + 50.f * uiScale + row * lineHeight});
                DrawText(window, notes[index], static_cast<unsigned int>(17.f * uiScale), kText,
                         {x + 150.f * uiScale, y + 49.f * uiScale + row * lineHeight});
            }
        }
    }

    DrawText(window, m_page == 0
                         ? "[ARROWS] SELECT ITEM   [ENTER] OPTIONS   [ESC] RETURN   (PAGE ARROWS ABOVE)"
                         : "[1-3] SELECT   [LEFT/RIGHT] CYCLE   [ESC] RETURN   [UP/DOWN] SCROLL RECORDS   [ENTER] READ FIRST VISIBLE",
             static_cast<unsigned int>(14.f * uiScale), kMuted, {m_panel.left + pad, footerY + 5.f * uiScale});
    if (m_dropAmountMode) {
        sf::RectangleShape modalShade({w, h});
        modalShade.setFillColor(sf::Color(0, 0, 0, 190));
        window->draw(modalShade);
        const sf::Vector2f modalSize(std::min(440.f * uiScale, w - 32.f), 220.f * uiScale);
        const sf::Vector2f modalPosition((w - modalSize.x) * .5f, (h - modalSize.y) * .5f);
        DrawPanel(window, sf::FloatRect(modalPosition.x, modalPosition.y, modalSize.x, modalSize.y));
        DrawText(window, "DROP ITEMS", static_cast<unsigned int>(23.f * uiScale), kAlert,
                 {modalPosition.x + 24.f * uiScale, modalPosition.y + 22.f * uiScale});
        int maxDropAmount = 0;
        if (context->m_world && context->m_world->GetCurrentMap() && context->m_entityManager) {
            const int player = context->m_world->GetCurrentMap()->GetPlayerId();
            C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(player, Component::Inventory);
            const InventorySlot *slot = inventory ? inventory->GetSlot(m_dropSlot) : nullptr;
            if (slot && !slot->isEmpty()) maxDropAmount = slot->m_amount;
        }
        DrawText(window, "AMOUNT  " + (m_dropAmountText.empty() ? std::string("_") : m_dropAmountText) +
                         "  /  MAX " + std::to_string(maxDropAmount),
                 static_cast<unsigned int>(22.f * uiScale), kText,
                 {modalPosition.x + 24.f * uiScale, modalPosition.y + 82.f * uiScale});
        if (!m_dropAmountError.empty()) {
            DrawText(window, m_dropAmountError, static_cast<unsigned int>(13.f * uiScale), kAlert,
                     {modalPosition.x + 24.f * uiScale, modalPosition.y + 126.f * uiScale});
        }
        DrawText(window, "[ENTER] CONFIRM    [ESC] CANCEL    [BACKSPACE] ERASE",
                 static_cast<unsigned int>(13.f * uiScale), kMuted,
                 {modalPosition.x + 24.f * uiScale, modalPosition.y + 160.f * uiScale});
    }
}

void State_FieldTerminal::Close(EventDetails *) {
    if (m_dropAmountMode) {
        m_dropAmountMode = false;
        m_dropAmountText.clear();
        m_dropAmountError.clear();
        m_inventoryNotice = "DROP CANCELLED";
        return;
    }
    if (GUI_Droplist *dropdown = GetItemActionDropdown(); dropdown && dropdown->IsOpen()) {
        dropdown->Close();
        if (GUI_Interface *iface = dropdown->GetOwner()) {
            iface->SetActive(false);
            iface->RedrawControls();
        }
        return;
    }
    if (m_craftSelectMode) {
        m_craftSelectMode = false;
        m_inventoryNotice = "CRAFTING CANCELLED";
        return;
    }
    m_stateManager->SwitchTo(StateType::Game);
}

void State_FieldTerminal::PreviousPage(EventDetails *) {
    if (m_dropAmountMode) { return; }
    if (GUI_Droplist *dropdown = GetItemActionDropdown(); dropdown && dropdown->IsOpen()) { return; }
    if (m_page == 0) {
        NavigateInventory(-1);
        return;
    }
    SetPage((m_page + 2) % 3);
}

void State_FieldTerminal::NextPage(EventDetails *) {
    if (m_dropAmountMode) { return; }
    if (GUI_Droplist *dropdown = GetItemActionDropdown(); dropdown && dropdown->IsOpen()) { return; }
    if (m_page == 0) {
        NavigateInventory(1);
        return;
    }
    SetPage((m_page + 1) % 3);
}

void State_FieldTerminal::SelectInventory(EventDetails *) { SetPage(0); }
void State_FieldTerminal::SelectMap(EventDetails *) { SetPage(1); }
void State_FieldTerminal::SelectNotes(EventDetails *) { SetPage(2); }

void State_FieldTerminal::ScrollNotesUp(EventDetails *) {
    if (m_dropAmountMode) { return; }
    if (GUI_Droplist *dropdown = GetItemActionDropdown(); dropdown && dropdown->IsOpen()) {
        dropdown->SetSelectedIndex(
            (dropdown->GetSelectedIndex() + dropdown->GetOptions().size() - 1) % dropdown->GetOptions().size());
        if (GUI_Interface *iface = dropdown->GetOwner()) iface->RedrawControls();
        return;
    }
    if (m_page == 0) {
        NavigateInventory(-static_cast<int>(INVENTORY_GRID_COLUMNS));
        return;
    }
    if (m_page == 2 && m_noteOffset > 0) { --m_noteOffset; }
}

void State_FieldTerminal::ScrollNotesDown(EventDetails *) {
    if (m_dropAmountMode) { return; }
    if (GUI_Droplist *dropdown = GetItemActionDropdown(); dropdown && dropdown->IsOpen()) {
        dropdown->SetSelectedIndex((dropdown->GetSelectedIndex() + 1) % dropdown->GetOptions().size());
        if (GUI_Interface *iface = dropdown->GetOwner()) iface->RedrawControls();
        return;
    }
    if (m_page == 0) {
        NavigateInventory(static_cast<int>(INVENTORY_GRID_COLUMNS));
        return;
    }
    if (m_page == 2) { ++m_noteOffset; }
}

void State_FieldTerminal::SetPage(int page) {
    if (m_dropAmountMode) { return; }
    m_page = std::max(0, std::min(2, page));
    if (GUI_Droplist *dropdown = GetItemActionDropdown()) {
        dropdown->Close();
        dropdown->SetActive(false);
        if (GUI_Interface *iface = dropdown->GetOwner()) {
            iface->SetActive(false);
            iface->RedrawControls();
        }
    }
    m_craftSelectMode = false;
}

void State_FieldTerminal::NavigateInventory(int delta) {
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context || !context->m_world || !context->m_world->GetCurrentMap() || !context->m_entityManager) { return; }
    const int player = context->m_world->GetCurrentMap()->GetPlayerId();
    C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(player, Component::Inventory);
    if (!inventory || inventory->GetSlotCount() == 0) { return; }
    if ((delta == -1 && m_selectedInventorySlot % INVENTORY_GRID_COLUMNS == 0) ||
        (delta == 1 && m_selectedInventorySlot % INVENTORY_GRID_COLUMNS == INVENTORY_GRID_COLUMNS - 1))
        return;
    const std::size_t last = inventory->GetSlotCount() - 1;
    const long long next = static_cast<long long>(m_selectedInventorySlot) + delta;
    if (next < 0 || next > static_cast<long long>(last)) return;
    std::size_t candidate = static_cast<std::size_t>(next);
    const InventorySlot *slot = inventory->GetSlot(candidate);
    if (slot && slot->m_isContinuation) {
        const std::size_t parent = slot->m_parentIndex;
        if (delta == 1) {
            const InventorySlot *parentSlot = inventory->GetSlot(parent);
            const Items::ItemDef *def = parentSlot && context->m_itemManager
                                            ? context->m_itemManager->GetItemDef(parentSlot->m_itemId)
                                            : nullptr;
            candidate = parent + (def ? def->m_slotWidth : 1u);
            if (candidate >= inventory->GetSlotCount() || candidate / INVENTORY_GRID_COLUMNS != parent /
                INVENTORY_GRID_COLUMNS) return;
        } else candidate = parent;
    }
    if (candidate >= inventory->GetSlotCount()) return;
    if (const InventorySlot *nextSlot = inventory->GetSlot(candidate); nextSlot && nextSlot->m_isContinuation)
        candidate = nextSlot->m_parentIndex;
    m_selectedInventorySlot = candidate;
}

void State_FieldTerminal::OpenItemActions(EventDetails *) {
    if (m_page == 2) {
        const auto &notes = m_stateManager->GetSharedContext()->m_readNotes;
        if (m_noteOffset < notes.size()) { m_stateManager->ReadNote(notes[m_noteOffset]); }
        return;
    }
    if (m_page != 0) { return; }
    if (m_dropAmountMode) {
        int amount = 0;
        for (char digit: m_dropAmountText) amount = amount * 10 + (digit - '0');
        SharedContext *context = m_stateManager->GetSharedContext();
        const int player = context->m_world->GetCurrentMap()->GetPlayerId();
        C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(player, Component::Inventory);
        const InventorySlot *slot = inventory ? inventory->GetSlot(m_dropSlot) : nullptr;
        if (!inventory || !slot || slot->isEmpty() || amount <= 0 || amount > slot->m_amount) {
            m_dropAmountError = "ENTER A QUANTITY FROM 1 TO " + std::to_string(slot ? slot->m_amount : 0);
            return;
        }
        const Items::ItemDef *def = context->m_itemManager
                                        ? context->m_itemManager->GetItemDef(slot->m_itemId)
                                        : nullptr;
        if (!inventory->RemoveFromSlot(m_dropSlot, amount)) {
            m_dropAmountError = "COULD NOT DROP THAT AMOUNT";
            return;
        }
        m_inventoryNotice = "DROPPED " + std::to_string(amount) + " " + (def ? def->m_name : "ITEM");
        m_dropAmountMode = false;
        m_dropAmountText.clear();
        m_dropAmountError.clear();
        return;
    }
    GUI_Droplist *dropdown = GetItemActionDropdown();
    if (!dropdown) return;
    if (dropdown->IsOpen()) {
        ExecuteItemAction(dropdown->GetSelectedIndex());
        return;
    }
    if (m_craftSelectMode) {
        SharedContext *ctx = m_stateManager->GetSharedContext();
        if (!ctx || !ctx->m_world || !ctx->m_world->GetCurrentMap() || !ctx->m_entityManager) return;
        const int player = ctx->m_world->GetCurrentMap()->GetPlayerId();
        C_Inventory *inv = ctx->m_entityManager->GetComponent<C_Inventory>(player, Component::Inventory);
        const InventorySlot *a = inv ? inv->GetSlot(m_craftFirstSlot) : nullptr;
        const InventorySlot *b = inv ? inv->GetSlot(m_selectedInventorySlot) : nullptr;
        if (a && b && !a->isEmpty() && !b->isEmpty() && inv->Craft(a->m_itemId, b->m_itemId))
            m_inventoryNotice = "CRAFT SUCCESSFUL";
        else m_inventoryNotice = "NO RECIPE OR INGREDIENTS UNAVAILABLE";
        m_craftSelectMode = false;
        return;
    }
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context || !context->m_world || !context->m_world->GetCurrentMap() || !context->m_entityManager) { return; }
    const int player = context->m_world->GetCurrentMap()->GetPlayerId();
    C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(player, Component::Inventory);
    const InventorySlot *slot = inventory ? inventory->GetSlot(m_selectedInventorySlot) : nullptr;
    if (!slot || slot->isEmpty()) { return; }
    dropdown->SetSelectedIndex(0);
    m_inventoryNotice.clear();
    const float scale = std::max(.78f, std::min(1.45f, std::min(
                                                    context->m_wind->GetWindowSize().x / 1100.f,
                                                    context->m_wind->GetWindowSize().y / 650.f)));
    const float width = std::min(220.f * scale, m_panel.width * .34f);
    dropdown->SetSize({width, 40.f * scale});
    dropdown->SetPosition({m_panel.left + m_panel.width * .66f, m_panel.top + m_panel.height * .68f});
    dropdown->ApplyStyle();
    if (GUI_Interface *iface = dropdown->GetOwner()) iface->SetActive(true);
    dropdown->SetActive(true);
    dropdown->Open();
    if (GUI_Interface *iface = dropdown->GetOwner()) iface->RedrawControls();
}

void State_FieldTerminal::ExecuteItemAction(std::size_t action) {
    GAMELL_PROFILE_SCOPE("State_FieldTerminal::ExecuteItemAction");
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context || !context->m_world || !context->m_world->GetCurrentMap() || !context->m_entityManager) { return; }
    const int player = context->m_world->GetCurrentMap()->GetPlayerId();
    C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(player, Component::Inventory);
    const InventorySlot *slot = inventory ? inventory->GetSlot(m_selectedInventorySlot) : nullptr;
    const Items::ItemDef *def = slot && !slot->isEmpty() && context->m_itemManager
                                    ? context->m_itemManager->GetItemDef(slot->m_itemId)
                                    : nullptr;
    if (!def) return;
    if (GUI_Droplist *dropdown = GetItemActionDropdown()) {
        dropdown->Close();
        dropdown->SetActive(false);
        if (GUI_Interface *iface = dropdown->GetOwner()) {
            iface->SetActive(false);
            iface->RedrawControls();
        }
    }
    switch (action) {
        case 3:
            m_stateManager->ExamineItem(slot->m_itemId);
            break;
        case 0: {
            const std::size_t slotIndex = m_selectedInventorySlot;
            const InventorySlot *slot = inventory->GetSlot(slotIndex);
            const Items::ItemDef *def = slot && context->m_itemManager
                                            ? context->m_itemManager->GetItemDef(slot->m_itemId)
                                            : nullptr;

            if (!slot || slot->isEmpty() || !def) {
                m_inventoryNotice = "NO ITEM TO USE";
                break;
            }

            // Apply the item's effect here.
            // For example: restore health, if this item is a healing item.

            if (inventory->Use(slotIndex)) {
                m_inventoryNotice = "USED " + def->m_name;
            }
            break;
        }
        case 1:
            m_craftFirstSlot = m_selectedInventorySlot;
            m_craftSelectMode = true;
            m_inventoryNotice = "CRAFT // SELECT SECOND INGREDIENT, THEN PRESS ENTER";
            break;
        case 2:
            m_dropSlot = m_selectedInventorySlot;
            m_dropAmountText.clear();
            m_dropAmountError.clear();
            m_dropAmountMode = true;
            m_inventoryNotice.clear();
            break;
    }
}

void State_FieldTerminal::HandleDropTextEntered(EventDetails *details) {
    if (!m_dropAmountMode || !details) { return; }
    if (details->m_textEntered >= '0' && details->m_textEntered <= '9' && m_dropAmountText.size() < 6) {
        m_dropAmountText.push_back(static_cast<char>(details->m_textEntered));
        m_dropAmountError.clear();
    }
}

void State_FieldTerminal::HandleDropBackspace(EventDetails *) {
    if (!m_dropAmountMode || m_dropAmountText.empty()) { return; }
    m_dropAmountText.pop_back();
    m_dropAmountError.clear();
}

void State_FieldTerminal::SetupItemActionDropdown() {
    SharedContext *context = m_stateManager->GetSharedContext();
    GUI_Manager *gui = context ? context->m_guiManager : nullptr;
    if (!gui || !gui->AddInterface(m_state, ItemActionInterfaceName)) return;
    GUI_Interface *iface = gui->GetInterface(m_state, ItemActionInterfaceName);
    iface->SetActive(false);
    iface->SetPosition({0.f, 0.f});
    iface->SetSize({
        static_cast<float>(context->m_wind->GetWindowSize().x), static_cast<float>(context->m_wind->GetWindowSize().y)
    });
    if (!iface->AddElement(GUI_ElementType::Droplist, ItemActionDropdownName)) return;
    GUI_Element *element = iface->GetElement(ItemActionDropdownName);
    gui->LoadStyle("ListBottomLabel.style", element);
    element->SetSize({220.f, 40.f});
    element->SetPosition({0.f, 0.f});
    element->ApplyStyle();
    element->SetActive(false);
    GUI_Droplist *dropdown = dynamic_cast<GUI_Droplist *>(element);
    dropdown->SetColors(kInset, sf::Color(92, 20, 27, 255), kFrame, kText);
    dropdown->AddOption("Use");
    dropdown->AddOption("Craft");
    dropdown->AddOption("Drop");
    dropdown->AddOption("Examine");
    iface->RedrawControls();
    EventManager *events = context->m_eventManager;
    events->AddDynamicBinding(ItemActionCallbackName, EventType::GUI_Click, ItemActionInterfaceName,
                              ItemActionDropdownName);
    events->AddCallback(m_state, ItemActionCallbackName, &State_FieldTerminal::HandleItemActionSelected, this);
    m_dynamicBindings.push_back(ItemActionCallbackName);
}

GUI_Droplist *State_FieldTerminal::GetItemActionDropdown() const {
    SharedContext *context = m_stateManager->GetSharedContext();
    GUI_Interface *iface = context && context->m_guiManager
                               ? context->m_guiManager->GetInterface(m_state, ItemActionInterfaceName)
                               : nullptr;
    return iface ? dynamic_cast<GUI_Droplist *>(iface->GetElement(ItemActionDropdownName)) : nullptr;
}

void State_FieldTerminal::HandleItemActionSelected(EventDetails *) {
    GUI_Droplist *dropdown = GetItemActionDropdown();
    if (dropdown && dropdown->WasOptionSelectedOnClick()) ExecuteItemAction(dropdown->GetSelectedIndex());
}

void State_FieldTerminal::HandleClick(EventDetails *details) {
    if (!details || m_dropAmountMode) { return; }
    m_draggingItem = false;
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context || !context->m_wind) { return; }
    Window *wind = m_stateManager->GetSharedContext()->m_wind;
    const sf::Vector2f point = wind->GetRenderWindow()->mapPixelToCoords(
        details->m_mouse, *wind->GetUIView());
    const float pad = std::max(16.f, std::min(34.f, m_panel.width * .022f));
    const float uiScale = std::max(.78f, std::min(1.45f, std::min(
                                                      wind->GetWindowSize().x / 1100.f,
                                                      wind->GetWindowSize().y / 650.f)));
    const float tabY = m_panel.top + 15.f * uiScale + 72.f * uiScale;
    const float tabHeight = 48.f * uiScale;
    const float arrowW = 34.f * uiScale;
    const float tabW = (m_panel.width - 2.f * pad - 2.f * arrowW) / 3.f;
    if (point.y >= tabY && point.y <= tabY + tabHeight &&
        point.x >= m_panel.left + pad && point.x <= m_panel.left + m_panel.width - pad) {
        if (point.x < m_panel.left + pad + arrowW) {
            SetPage((m_page + 2) % 3);
            return;
        }
        if (point.x > m_panel.left + m_panel.width - pad - arrowW) {
            SetPage((m_page + 1) % 3);
            return;
        }
        const int page = static_cast<int>((point.x - (m_panel.left + pad + arrowW)) / tabW);
        if (page >= 0 && page < 3) { SetPage(page); }
        return;
    }
    if (m_page != 0 || !context->m_world || !context->m_world->GetCurrentMap() || !context->m_entityManager) { return; }

    const float contentTop = tabY + tabHeight + 10.f * uiScale;
    const float footerY = m_panel.top + m_panel.height - 38.f * uiScale;
    const float contentHeight = std::max(80.f, footerY - contentTop - 8.f * uiScale);
    const sf::FloatRect content(m_panel.left + pad, contentTop, m_panel.width - pad * 2.f, contentHeight);
    const int playerId = context->m_world->GetCurrentMap()->GetPlayerId();
    C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(playerId, Component::Inventory);
    if (!inventory) { return; }
    if (ArrangeButtonBounds(content, uiScale).contains(point)) {
        m_inventoryNotice = inventory->Rearrange() ? "INVENTORY ARRANGED" : "INVENTORY COULD NOT BE ARRANGED";
        m_selectedInventorySlot = 0;
        return;
    }
    const InventoryLayout layout = MakeInventoryLayout(content, uiScale, inventory->GetSlotCount());
    for (std::size_t i = 0; i < inventory->GetSlotCount(); ++i) {
        const unsigned col = static_cast<unsigned>(i % layout.columns);
        const unsigned row = static_cast<unsigned>(i / layout.columns);
        const sf::FloatRect cell(layout.listX + col * (layout.cellSize + layout.gap),
                                 layout.gridTop + row * (layout.cellSize + layout.gap), layout.cellSize,
                                 layout.cellSize);
        if (cell.contains(point)) {
            const InventorySlot *selected = inventory->GetSlot(i);
            m_selectedInventorySlot = selected && selected->m_isContinuation ? selected->m_parentIndex : i;
            const InventorySlot *source = inventory->GetSlot(m_selectedInventorySlot);
            if (source && !source->isEmpty()) {
                m_dragSourceSlot = m_selectedInventorySlot;
                m_draggingItem = true;
            }
            if (GUI_Droplist *dropdown = GetItemActionDropdown()) {
                dropdown->Close();
                dropdown->SetActive(false);
                if (GUI_Interface *iface = dropdown->GetOwner()) {
                    iface->SetActive(false);
                    iface->RedrawControls();
                }
            }
            m_inventoryNotice.clear();
            return;
        }
    }
}

void State_FieldTerminal::HandleRelease(EventDetails *details) {
    if (!m_draggingItem || !details || m_dropAmountMode) {
        m_draggingItem = false;
        return;
    }
    m_draggingItem = false;
    if (m_page != 0) { return; }
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context || !context->m_wind || !context->m_world ||
        !context->m_world->GetCurrentMap() || !context->m_entityManager) { return; }
    Window *wind = context->m_wind;
    const sf::Vector2f point = wind->GetRenderWindow()->mapPixelToCoords(details->m_mouse, *wind->GetUIView());
    const float pad = std::max(16.f, std::min(34.f, m_panel.width * .022f));
    const float uiScale = std::max(.78f, std::min(1.45f, std::min(
                                                      wind->GetWindowSize().x / 1100.f,
                                                      wind->GetWindowSize().y / 650.f)));
    const float tabY = m_panel.top + 15.f * uiScale + 72.f * uiScale;
    const float contentTop = tabY + 48.f * uiScale + 10.f * uiScale;
    const float footerY = m_panel.top + m_panel.height - 38.f * uiScale;
    const float contentHeight = std::max(80.f, footerY - contentTop - 8.f * uiScale);
    const sf::FloatRect content(m_panel.left + pad, contentTop, m_panel.width - pad * 2.f, contentHeight);
    const int playerId = context->m_world->GetCurrentMap()->GetPlayerId();
    C_Inventory *inventory = context->m_entityManager->GetComponent<C_Inventory>(playerId, Component::Inventory);
    if (!inventory) { return; }
    const InventoryLayout layout = MakeInventoryLayout(content, uiScale, inventory->GetSlotCount());
    for (std::size_t index = 0; index < inventory->GetSlotCount(); ++index) {
        const unsigned col = static_cast<unsigned>(index % layout.columns);
        const unsigned row = static_cast<unsigned>(index / layout.columns);
        const sf::FloatRect cell(layout.listX + col * (layout.cellSize + layout.gap),
                                 layout.gridTop + row * (layout.cellSize + layout.gap), layout.cellSize,
                                 layout.cellSize);
        if (!cell.contains(point)) { continue; }
        const InventorySlot *target = inventory->GetSlot(index);
        const std::size_t targetIndex = target && target->m_isContinuation ? target->m_parentIndex : index;
        if (targetIndex == m_dragSourceSlot) { return; }
        if (inventory->MoveItem(m_dragSourceSlot, targetIndex)) {
            m_selectedInventorySlot = targetIndex;
            m_inventoryNotice = "ITEM MOVED";
        } else {
            m_inventoryNotice = "ITEM DOES NOT FIT THERE";
        }
        return;
    }
}
