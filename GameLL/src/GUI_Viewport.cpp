#include "S_Lighting.h"
#include "dev/Profiler.h"
#include "GUI_Viewport.h"
#include "GUI_Interface.h"
#include <cmath>
#include "S_Renderer.h"
#include "GUI_Manager.h"

GUI_Viewport::GUI_Viewport(const std::string &i_name, GUI_Interface *i_owner) : GUI_Element(
        i_name, GUI_ElementType::Viewport, i_owner), m_hoverTilePos(-1, -1),
    m_clickedTileInfo(nullptr), m_cameraSpeed(300.f) {
    m_view.reset(sf::FloatRect(0.f, 0.f, 1.f, 1.f));
}

GUI_Viewport::~GUI_Viewport() {
    // The element can be destroyed before SetContext() was ever called.
    if (m_context && m_context->m_eventManager) {
        m_context->m_eventManager->RemoveCallback(StateType::Developement, "Key_S");
        m_context->m_eventManager->RemoveCallback(StateType::Developement, "Editor_EraseTile");

        m_context->m_eventManager->RemoveBinding("Editor_EraseTile");
        m_context->m_eventManager->RemoveCallback(StateType::Developement, "Editor_EntityPicker");
        m_context->m_eventManager->RemoveBinding("Editor_EntityPicker");
        m_context->m_eventManager->RemoveCallback(StateType::Developement, "Editor_DeleteEntity");
        m_context->m_eventManager->RemoveBinding("Editor_DeleteEntity");
        m_context->m_eventManager->RemoveCallback(StateType::Developement, "Editor_BackspaceEntity");
        m_context->m_eventManager->RemoveBinding("Editor_BackspaceEntity");
    }
}

void GUI_Viewport::ReadIn(std::stringstream &i_stream) {
    i_stream >> m_cameraSpeed;
}

sf::Vector2f GUI_Viewport::GetWorldPerPixel() {
    // The view keeps the world size it was given at creation while the element
    // scales with the window, which is what makes map tiles scale with the screen.
    // Every screen <-> world conversion has to go through this ratio.
    const sf::Vector2f size = GetSize();
    const sf::Vector2f viewSize = m_view.getSize();
    return sf::Vector2f(
        (size.x > 0.f && viewSize.x > 0.f) ? viewSize.x / size.x : 1.f,
        (size.y > 0.f && viewSize.y > 0.f) ? viewSize.y / size.y : 1.f);
}

sf::Vector2f GUI_Viewport::ToWorld(sf::Vector2f point) {
    const auto ratio = GetWorldPerPixel();
    const auto local = point - GetGlobalPosition();
    return m_view.getCenter() - m_view.getSize() * .5f + sf::Vector2f(local.x * ratio.x, local.y * ratio.y);
}

void GUI_Viewport::GenerateHitboxes() {
    GAMELL_PROFILE_SCOPE("GUI_Viewport::GenerateHitboxes");
    auto *component = m_selectedEntity < 0
                          ? nullptr
                          : m_context->m_entityManager->GetComponent<C_SpriteSheet>(
                              m_selectedEntity, Component::SpriteSheet);
    m_dragging = false;
    m_entityPicker.Close();
    m_boxEditor.Open(*m_textureManager, component ? component->GetSpriteSheet() : nullptr,
                     sf::FloatRect(GetGlobalPosition(), GetSize()));
}

void GUI_Viewport::SetEntityEditing(bool enabled) {
    CloseEntityPicker();
    if (enabled != m_editEntities) {
        auto *panel = m_owner->GetGuiManager()->GetInterface(StateType::Developement, "ListBottom");
        if (auto *button = panel ? panel->GetElement("EditEntities") : nullptr) {
            button->SetText(enabled ? "Finish editing" : "Edit entities");
            button->ApplyStyle();
        }
    }
    m_editEntities = enabled;
    m_selectedEntity = -1;
    m_dragging = false;
}

void GUI_Viewport::DragEntity(sf::Vector2f point) {
    if (!m_dragging || point == m_lastDragPoint || !IsInside(point)) { return; }
    m_lastDragPoint = point;
    if (auto *map = m_world->GetCurrentMap()) {
        map->MoveEditorEntity(m_selectedEntity, ToWorld(point) + m_grabOffset);
    }
}

void GUI_Viewport::FinishEntityDrag(sf::Vector2f point) {
    if (m_boxEditor.IsOpen()) {
        m_boxEditor.Release(point);
        return;
    }
    DragEntity(point);
    m_dragging = false;
}

sf::FloatRect GUI_Viewport::DeleteButtonBounds() {
    const float scale = GetScale();
    const auto origin = GetGlobalPosition();
    return {origin.x + 8.f * scale, origin.y + 32.f * scale, 144.f * scale, 30.f * scale};
}

void GUI_Viewport::DeleteSelectedEntity(EventDetails *) {
    if (m_boxEditor.IsOpen() || !m_editEntities || m_selectedEntity < 0 || !m_world) { return; }
    auto *map = m_world->GetCurrentMap();
    if (!map || !map->RemoveEditorEntity(m_selectedEntity)) { return; }
    m_selectedEntity = -1;
    m_dragging = false;
}

void GUI_Viewport::OnClick(const sf::Vector2f &i_mousePos) {
    SetState(GUI_ElementState::Clicked);
    if (m_boxEditor.IsOpen()) {
        m_boxEditor.Click(i_mousePos);
        return;
    }
    const auto worldPos = ToWorld(i_mousePos);

    if (m_entityPicker.IsOpen()) {
        const int placed = m_entityPicker.Click(i_mousePos, worldPos);
        if (placed >= 0) {
            SetEntityEditing(true);
            m_selectedEntity = placed;
        }
        return;
    }
    if (m_editEntities) {
        if (m_selectedEntity >= 0 && DeleteButtonBounds().contains(i_mousePos)) {
            DeleteSelectedEntity(nullptr);
            return;
        }
        auto *map = m_world->GetCurrentMap();
        m_selectedEntity = map ? map->PickEditorEntity(worldPos, m_layerIndex, m_grabOffset) : -1;
        m_dragging = m_selectedEntity >= 0;
        m_lastDragPoint = i_mousePos;
        return;
    }
    m_clickedTilePos.x = static_cast<int>(std::floor(worldPos.x / Sheet::Tile_Size));
    m_clickedTilePos.y = static_cast<int>(std::floor(worldPos.y / Sheet::Tile_Size));
    ChangeMap();
}

void GUI_Viewport::OnRelease() {
    SetState(GUI_ElementState::Neutral);
}

void GUI_Viewport::OnHover(const sf::Vector2f &i_mousePos) {
    SetState(GUI_ElementState::Focused);
    if (m_boxEditor.IsOpen()) {
        m_boxEditor.Drag(i_mousePos);
        return;
    }
    if (m_editEntities) {
        DragEntity(i_mousePos);
        return;
    }
    const sf::Vector2f wpp = GetWorldPerPixel();
    const sf::Vector2f viewTopLeft = m_view.getCenter() - m_view.getSize() * 0.5f;
    const sf::Vector2f local = i_mousePos - GetGlobalPosition();
    const sf::Vector2f worldPos(viewTopLeft.x + local.x * wpp.x,
                                viewTopLeft.y + local.y * wpp.y);
    const int tileX = static_cast<int>(std::floor(worldPos.x / Sheet::Tile_Size));
    const int tileY = static_cast<int>(std::floor(worldPos.y / Sheet::Tile_Size));

    m_hoverTilePos = {tileX, tileY};
    // The brush is drawn straight to the window, not through m_view, so world
    // offsets are divided back into pixels and the sprite is scaled so that one
    // texture tile covers exactly one on-screen tile.
    const float drawX = std::round(GetGlobalPosition().x) +
                        (tileX * static_cast<float>(Sheet::Tile_Size) - viewTopLeft.x) / wpp.x;

    const float drawY = std::round(GetGlobalPosition().y) +
                        (tileY * static_cast<float>(Sheet::Tile_Size) - viewTopLeft.y) / wpp.y;
    m_hoverTile.setPosition(drawX, drawY);
    m_hoverTile.setScale(1.f / wpp.x, 1.f / wpp.y);
}

void GUI_Viewport::OnLeave() {
    SetState(GUI_ElementState::Neutral);
    m_hoverTilePos = {-1, -1};
}

void GUI_Viewport::Update(float i_dT) {
    GAMELL_PROFILE_SCOPE("GUI_Viewport::Update");
    if (m_boxEditor.IsOpen()) {
        m_boxEditor.Update(i_dT);
        return;
    }
    if (m_entityPicker.IsOpen()) {
        m_entityPicker.Update(i_dT);
        return;
    }
    if (m_dragging && !GetWindow()->GetRenderWindow()->hasFocus()) { m_dragging = false; }
    // made not through bindings because in gui elements we have no access to gui_manager to get sharedcontext
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
        m_view.move(-m_cameraSpeed * i_dT, 0);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
        m_view.move(m_cameraSpeed * i_dT, 0);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
        m_view.move(0, -m_cameraSpeed * i_dT);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
        m_view.move(0, m_cameraSpeed * i_dT);
}

void GUI_Viewport::Draw(sf::RenderTarget *i_target) {
}

void GUI_Viewport::UpdateViewportRect() {
    Window *wind = GetWindow();
    if (!wind) { return; }
    const sf::Vector2u windowSize = wind->GetWindowSize();
    if (windowSize.x == 0 || windowSize.y == 0) { return; }
    const sf::Vector2f globalPos = GetGlobalPosition();
    const sf::Vector2f size = GetSize();
    m_view.setViewport(sf::FloatRect(
        globalPos.x / windowSize.x, globalPos.y / windowSize.y,
        size.x / windowSize.x, size.y / windowSize.y));
}

void GUI_Viewport::OnResize(const sf::Vector2f &i_scale) {
    m_dragging = false;
    CloseEntityPicker();
    GUI_Element::OnResize(i_scale);
    // Update the rect now rather than waiting for the next DrawOverlay: for one
    // frame after a resize, hit-testing would otherwise use the new element
    // geometry while the renderer still had the previous rect, so a click in
    // that frame landed on the wrong tile.
    UpdateViewportRect();
}

void GUI_Viewport::DrawOverlay(sf::RenderTarget *i_target) {
    GAMELL_PROFILE_SCOPE("GUI_Viewport::DrawOverlay");
    UpdateCamera(static_cast<sf::RenderWindow *>(i_target));
    Window *wind = GetWindow();
    if (!wind) { return; }
    const sf::Vector2u windowSize = wind->GetWindowSize();
    if (windowSize.x == 0 || windowSize.y == 0) { return; }
    UpdateViewportRect();
    sf::View oldView = i_target->getView();
    i_target->setView(m_view);
    auto *systems = m_owner->GetGuiManager()
            ->GetSharedContext()->m_systemManager;

    auto *renderer = systems->GetSystem<S_Renderer>(System::Renderer);

    if (renderer) { renderer->RenderWorld(*i_target, m_view, m_world); }
    else if (m_world) {
        for (unsigned layer=0; layer<Sheet::Num_Layers; ++layer) { m_world->Draw(*i_target,m_view,layer); }
    }
    const auto overlay = static_cast<Lighting::Overlay>(wind->LightDebugMode());
    if ((overlay == Lighting::Overlay::Geometry || overlay == Lighting::Overlay::Collision ||
         overlay == Lighting::Overlay::Layers) && m_world && m_world->GetCurrentMap()) {
        if (auto *lighting = systems->GetSystem<S_Lighting>(System::Lighting)) {
            lighting->DrawDebug(*i_target, *m_world->GetCurrentMap());
        }
    }
    if (m_editEntities && m_world && m_world->GetCurrentMap()) {
        m_world->GetCurrentMap()->DrawEntityHandles(*i_target, m_layerIndex, m_selectedEntity);
    }
    i_target->setView(oldView);
    if (m_boxEditor.IsOpen()) {
        if (auto *font = m_context->m_fontManager->GetResource("Main")) { m_boxEditor.Draw(*i_target, *font); }
        return;
    }
    if (m_entityPicker.IsOpen()) {
        if (auto *font = m_context->m_fontManager->GetResource("Main")) {
            const auto pixel = m_context->m_eventManager->GetMousePos(wind->GetRenderWindow());
            m_entityPicker.Draw(*i_target, *font, wind->GetRenderWindow()->mapPixelToCoords(pixel, *wind->GetUIView()));
        }
    } else if (m_editEntities) {
        if (auto *font = m_context->m_fontManager->GetResource("Main")) {
            sf::Text hint("Drag to move   |   Delete to remove   |   Esc to finish", *font,
                          std::max(10u, static_cast<unsigned>(16.f * GetScale())));
            hint.setPosition(GetGlobalPosition() + sf::Vector2f(8.f, 5.f));
            hint.setOutlineColor(sf::Color::Black);
            hint.setOutlineThickness(1.5f);
            i_target->draw(hint);
            if (m_selectedEntity >= 0) {
                const auto bounds = DeleteButtonBounds();
                sf::RectangleShape button(bounds.getSize());
                button.setPosition(bounds.getPosition());
                button.setFillColor(sf::Color(128, 52, 55));
                i_target->draw(button);
                sf::Text label("Delete selected", *font, hint.getCharacterSize());
                const auto text = label.getLocalBounds();
                label.setOrigin(text.left + text.width * .5f, text.top + text.height * .5f);
                label.setPosition(bounds.left + bounds.width * .5f, bounds.top + bounds.height * .5f);
                i_target->draw(label);
#ifdef GAMELL_ENABLE_3D
                InspectModel(*i_target, *font, hint.getCharacterSize());
#endif
            }
        }
    } else if (m_hoverTilePos.x != -1 && m_hoverTilePos.y != -1) {
        i_target->draw(m_hoverTile);
    }
}

void GUI_Viewport::ApplyBgStyle() {
    GUI_Element::ApplyBgStyle();
    m_styles[GUI_ElementState::Focused].m_size = m_styles[GUI_ElementState::Neutral].m_size;
    m_styles[GUI_ElementState::Clicked].m_size = m_styles[GUI_ElementState::Neutral].m_size;
}

bool GUI_Viewport::CloseEntityPicker() {
    if (m_boxEditor.IsOpen()) {
        m_boxEditor.Close();
        return true;
    }
    if (!m_entityPicker.IsOpen()) { return false; }
    m_entityPicker.Close();
    return true;
}

void GUI_Viewport::ShowEntityPalette() {
    auto *map = m_world ? m_world->GetCurrentMap() : nullptr;
    if (!map || !m_textureManager) { return; }
    const sf::FloatRect bounds(GetGlobalPosition(), GetSize());
    SetEntityEditing(false);
    const sf::Vector2f anchor(bounds.left + bounds.width, bounds.top + 12.f * GetScale());
    m_entityPicker.Open(*map, *m_textureManager, bounds, anchor, std::nullopt, m_layerIndex, GetScale());
}

void GUI_Viewport::OpenEntityPicker(EventDetails *details) {
    if (!details || !m_world || !m_textureManager || !GetWindow()) { return; }
    auto *map = m_world->GetCurrentMap();
    auto *window = GetWindow();
    const auto click = window->GetRenderWindow()->mapPixelToCoords(details->m_mouse, *window->GetUIView());
    const sf::FloatRect bounds(GetGlobalPosition(), GetSize());
    if (!map || !bounds.contains(click)) {
        CloseEntityPicker();
        return;
    }
    const auto local = click - GetGlobalPosition();
    const auto wpp = GetWorldPerPixel();
    const auto pos = m_view.getCenter() - m_view.getSize() * 0.5f +
                     sf::Vector2f(local.x * wpp.x, local.y * wpp.y);
    const auto limit = map->GetMapSize();
    if (pos.x < 0 || pos.y < 0 || pos.x >= limit.x * Sheet::Tile_Size || pos.y >= limit.y * Sheet::Tile_Size) {
        CloseEntityPicker();
        return;
    }
    SetEntityEditing(false);
    m_entityPicker.Open(*map, *m_textureManager, bounds, click, pos, m_layerIndex, GetScale());
}

void GUI_Viewport::CallbackSetup() {
    if (m_context) {
        if (m_context->m_eventManager) {
            m_context->m_eventManager->AddCallback(StateType::Developement, "Key_S", &GUI_Viewport::React, this);
        }
    }

    EventManager *events = m_context->m_eventManager;

    auto *remove = new Binding("Editor_DeleteEntity");
    remove->BindEvent(EventType::KeyDown, EventInfo(sf::Keyboard::Delete));
    if (!events->AddBinding(remove)) { delete remove; }
    events->AddCallback(StateType::Developement, "Editor_DeleteEntity", &GUI_Viewport::DeleteSelectedEntity, this);
    auto *backspace = new Binding("Editor_BackspaceEntity");
    backspace->BindEvent(EventType::KeyDown, EventInfo(sf::Keyboard::BackSpace));
    if (!events->AddBinding(backspace)) { delete backspace; }
    events->AddCallback(StateType::Developement, "Editor_BackspaceEntity", &GUI_Viewport::DeleteSelectedEntity, this);

    auto *picker = new Binding("Editor_EntityPicker");
    picker->BindEvent(EventType::MButtonDown, EventInfo(sf::Mouse::Right));
    if (!events->AddBinding(picker)) { delete picker; }
    events->AddCallback(StateType::Developement, "Editor_EntityPicker", &GUI_Viewport::OpenEntityPicker, this);

    auto *binding = new Binding("Editor_EraseTile");
    binding->BindEvent(
        EventType::KeyDown,
        EventInfo(sf::Keyboard::D)
    );

    if (!events->AddBinding(binding)) {
        delete binding;
    }

    events->AddCallback(
        StateType::Developement,
        "Editor_EraseTile",
        &GUI_Viewport::EraseHoveredTile,
        this
    );
    // Called once the window and geometry are set, so the viewport rect is right
    // from the first frame instead of only after the first DrawOverlay.
    UpdateViewportRect();
}

void GUI_Viewport::UpdateCamera(sf::RenderWindow *window) {
    sf::FloatRect viewSpace(
        m_view.getCenter() - m_view.getSize() / 2.f,
        m_view.getSize());

    if (!m_world || !m_world->GetCurrentMap()) { return; }
    sf::Vector2u mapSize = m_world->GetCurrentMap()->GetMapSize();

    float mapWidth = mapSize.x * Sheet::Tile_Size;
    float mapHeight = mapSize.y * Sheet::Tile_Size;

    if (viewSpace.left < 0.f)
        m_view.setCenter(m_view.getSize().x * 0.5f, m_view.getCenter().y);
    else if (viewSpace.left + viewSpace.width > mapWidth)
        m_view.setCenter(mapWidth - m_view.getSize().x * 0.5f,
                         m_view.getCenter().y);

    if (viewSpace.top < 0.f)
        m_view.setCenter(m_view.getCenter().x,
                         m_view.getSize().y * 0.5f);
    else if (viewSpace.top + viewSpace.height > mapHeight)
        m_view.setCenter(m_view.getCenter().x,
                         mapHeight - m_view.getSize().y * 0.5f);
}

sf::View &GUI_Viewport::GetView() {
    return m_view;
}

void GUI_Viewport::SetViewSize(const sf::Vector2f &i_size) {
    m_view.setSize(i_size);
}

void GUI_Viewport::SetViewCenter(const sf::Vector2f &i_pos) {
    m_view.setCenter(i_pos);
}

void GUI_Viewport::SetBrush(std::string &i_texture, int i_tileId) {
    if (i_tileId < 0) { return; }
    if (i_texture == "" || m_textureManager == nullptr) { return; }
    if (!m_textureManager->RequireResource(i_texture)) { return; }
    m_hoverTile.setTexture(*m_textureManager->GetResource(i_texture));
    int tilesPerRow = m_textureManager->GetResource(i_texture)->getSize().x / Sheet::Tile_Size;
    int x = i_tileId % tilesPerRow;
    int y = i_tileId / tilesPerRow;
    m_hoverTile.setTextureRect(sf::IntRect(x * Sheet::Tile_Size, y * Sheet::Tile_Size, Sheet::Tile_Size,
                                           Sheet::Tile_Size));
}

void GUI_Viewport::SetCameraSpeed(float i_speed) {
    m_cameraSpeed = i_speed;
}

void GUI_Viewport::SetHoverTilesPos(const sf::Vector2i &i_pos) {
    m_hoverTilePos = i_pos;
}

void GUI_Viewport::SetClickedTileInfo(TileInfo *i_info) {
    m_clickedTileInfo = i_info;
}

void GUI_Viewport::ChangeMap() {
    GAMELL_PROFILE_SCOPE("GUI_Viewport::ChangeMap");
    // Идём через Map::PlaceTile/RemoveTile, а не в m_tilemap напрямую: это единая точка
    // входа, через которую идёт и загрузка .map (см. Map.h). Правка карты руками мимо неё
    // теряла привязанную логику - сущность по материалу тайла не спавнилась в редакторе
    // (хотя тот же тайл из .map её спавнил), старая сущность при перекраске клетки
    // оставалась висеть без тайла под ней, а m_checkout у нового Tile оставался
    // неинициализированным и мог уехать в .map как ложный CHECKOUT при сохранении.
    if (!m_world) { return; }
    Map *m = m_world->GetCurrentMap();
    if (!m) { return; }

    // m_clickedTilePos знаковый: клик левее/выше карты даёт отрицательные координаты,
    // а PlaceTile/RemoveTile принимают unsigned - без проверки они бы завернулись
    // в огромное число и намусорили в тайлмапе.
    if (m_clickedTilePos.x < 0 || m_clickedTilePos.y < 0) { return; }
    const sf::Vector2u mapSize = m->GetMapSize();
    if (static_cast<unsigned int>(m_clickedTilePos.x) >= mapSize.x ||
        static_cast<unsigned int>(m_clickedTilePos.y) >= mapSize.y) {
        return;
    }
    if (m_layerIndex < 0 || m_layerIndex >= Sheet::Num_Layers) { return; }

    const unsigned int x = static_cast<unsigned int>(m_clickedTilePos.x);
    const unsigned int y = static_cast<unsigned int>(m_clickedTilePos.y);
    const unsigned int layer = static_cast<unsigned int>(m_layerIndex);

    if (!m_clickedTileInfo) {
        // пустая кисть = ластик, как и было раньше
        m->RemoveTile(x, y, layer);
        return;
    }
    // PlaceTile сам снимает старый тайл вместе с его сущностью
    m->PlaceTile(x, y, layer, m_clickedTileInfo);
}

void GUI_Viewport::ClearBrush() {
    m_hoverTilePos = {-1, -1};
    m_hoverTile.setTextureRect(sf::IntRect());
}

float &GUI_Viewport::GetCameraSpeed() {
    return m_cameraSpeed;
}

void GUI_Viewport::React(EventDetails *i_details) {
    //logic for saving map 
    if (!m_world) { return; }
    if (!m_world->GetCurrentMap()) { return; }
    m_world->GetCurrentMap()->SaveTiles();
}


void GUI_Viewport::EraseHoveredTile(EventDetails *) {
    if (EntityPickerOpen()) { return; }
    if (m_editEntities) {
        DeleteSelectedEntity(nullptr);
        return;
    }
    if (!m_world) {
        return;
    }

    Map *map = m_world->GetCurrentMap();
    if (!map) {
        return;
    }

    // OnLeave() already resets these coordinates to -1.
    if (m_hoverTilePos.x < 0 || m_hoverTilePos.y < 0 ||
        m_layerIndex < 0 || m_layerIndex >= Sheet::Num_Layers) {
        return;
    }

    const unsigned int x =
            static_cast<unsigned int>(m_hoverTilePos.x);
    const unsigned int y =
            static_cast<unsigned int>(m_hoverTilePos.y);
    const unsigned int layer =
            static_cast<unsigned int>(m_layerIndex);

    // GetTile checks bounds before RemoveTile calculates its key.
    if (!map->GetTile(x, y, layer)) {
        return;
    }

    map->RemoveTile(x, y, layer);
}

#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
#include <filesystem>
#include <iomanip>

void GUI_Viewport::InspectModel(sf::RenderTarget &target, sf::Font &font, unsigned textSize) {
    auto *entities = m_context->m_entityManager;
    auto *c = entities->GetComponent<C_Model3D>(m_selectedEntity, Component::Model3D);
    if (!c) { return; }
    auto *system = m_context->m_systemManager->GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
    namespace fs = std::filesystem;
    unsigned now = 0;
    if (GetWindow()->GetRenderWindow()->hasFocus()) {
        for (int i = 0; i < 10; ++i) {
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key(sf::Keyboard::F1 + i))) { now |= 1u << i; }
        }
    }
    const unsigned changed = now & ~m_inspectorKeys;
    m_inspectorKeys = now;
    auto pressed = [changed](int key) { return (changed & (1u << (key - 1))) != 0; };
    if (pressed(1)) {
        const auto dir = fs::path(Utils::GetWorkingDirectory()) / "Assets/Models";
        std::error_code error;
        std::vector<std::string> files;
        for (fs::directory_iterator it(dir, error), end; !error && it != end; it.increment(error)) {
            const auto &p = it->path();
            if (p.extension() == ".glb" || p.extension() == ".gltf") { files.push_back(p.filename().string()); }
        }
        std::sort(files.begin(), files.end());
        if (!files.empty()) {
            auto next = std::upper_bound(files.begin(), files.end(), c->file);
            c->open(system->models, next == files.end() ? files.front() : *next);
            m_nodePage = 0;
        }
    }
    if (pressed(2)) { c->style.scale = std::max(2.f, c->style.scale - 2); }
    if (pressed(3)) { c->style.scale = std::min(256.f, c->style.scale + 2); }
    if (pressed(4)) { c->style.rotation = std::fmod(c->style.rotation + 15.f, 360.f); }
    if (pressed(8)) { c->debug = !c->debug; }
    const bool hybrid = entities->HasComponent(m_selectedEntity, Component::SpriteSheet);
    if (pressed(9) && hybrid) { c->enabled = !c->enabled; }
    if (pressed(10)) { ++m_nodePage; }
    std::ostringstream text;
    text << std::fixed << std::setprecision(2) << "F1  " << c->file << "     " << (c->enabled ? "3D" : "2D")
         << "\nF2/F3  Scale " << c->style.scale << "    F4  Yaw " << c->style.rotation;
    if (c->pose) {
        auto &pose = *c->pose;
        const auto &clips = pose.asset->clips;
        if (pressed(5)) {
            int index = pose.asset->clip(c->preview) + 1;
            c->preview = index < int(clips.size()) ? clips[index].name : "";
            pose.paused = false;
        }
        if (pressed(6)) { pose.paused = !pose.paused; }
        if (pressed(7)) { pose.speed = pose.speed >= 2 ? .25f : pose.speed * 2; }
        text << "\nF5  " << (c->preview.empty() ? "Auto" : c->preview)
             << "    F6  " << (pose.paused ? "Play" : "Pause") << "    F7  " << pose.speed << "x"
             << "\nF8  Bones " << (c->debug ? "on" : "off") << (hybrid ? "    F9  2D / 3D" : "");
        std::vector<std::string> names;
        auto list = [&](const model3d::Pose &model, const std::string &prefix) {
            for (auto &node : model.asset->nodes) {
                if (!node.name.empty()) { names.push_back(prefix + node.name); }
            }
        };
        list(pose, "");
        if (c->weaponPose) { list(*c->weaponPose, "weapon / "); }
        const unsigned pages = std::max(1u, (unsigned(names.size()) + 7) / 8);
        m_nodePage %= pages;
        text << "\nF10  Nodes & sockets   " << m_nodePage + 1 << "/" << pages;
        for (unsigned i = m_nodePage * 8; i < names.size() && i < (m_nodePage + 1) * 8; ++i) {
            text << "\n   " << names[i];
        }
    } else { text << "\nLoad failed. F1 selects the next file."; }
    sf::Text label(text.str(), font, textSize);
    const auto size = label.getLocalBounds();
    sf::RectangleShape panel({size.width + 26, size.height + 28});
    panel.setPosition(GetGlobalPosition() + sf::Vector2f(8, textSize * 2.4f));
    panel.setFillColor(sf::Color(13, 19, 26, 228));
    label.setPosition(panel.getPosition() + sf::Vector2f(12, 9));
    target.draw(panel);
    target.draw(label);
}
#endif
