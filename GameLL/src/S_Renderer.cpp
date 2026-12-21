#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
#endif
#include "S_Renderer.h"
#include <cmath>
#include "C_Interactable.h"
#include "C_Collidable.h"
#include "C_HP.h"
#include "C_State.h"
#include "C_Weapon.h"

S_Renderer::S_Renderer(SystemManager *i_systemMgr) : S_Base(System::Renderer, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Position);
    req.turnOnBit((unsigned int) Component::SpriteSheet);
    m_requiredComponents.push_back(req);
    req.Clear();
#ifdef GAMELL_ENABLE_3D
    req.turnOnBit(unsigned(Component::Position));
    req.turnOnBit(unsigned(Component::Model3D));
    m_requiredComponents.push_back(req);
#endif

    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Direction_Changed, this);
}

S_Renderer::~S_Renderer() {
}

void S_Renderer::Update(float i_dT) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (auto &entity: m_entities) {
        C_Position *position = entities->GetComponent<C_Position>(entity, Component::Position);

        C_Drawable *drawable = nullptr;
        if (entities->HasComponent(entity, Component::SpriteSheet)) {
            drawable = entities->GetComponent<C_Drawable>(entity, Component::SpriteSheet);
        } else { continue; }
        drawable->UpdatePosition(position->GetPosition());
    }
}

void S_Renderer::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
    if (i_event == EntityEvent::Moving_Left || i_event == EntityEvent::Moving_Right
        || i_event == EntityEvent::Moving_Up || i_event == EntityEvent::Moving_Down ||
        i_event == EntityEvent::Elevation_Change || i_event == EntityEvent::Spawned
    ) {
        SortDrawables();
    }
}

void S_Renderer::Notify(const Message &i_message) {
    if (HasEntity(i_message.m_receiver)) {
        EntityMessage m = (EntityMessage) i_message.m_type;
        switch (m) {
            case EntityMessage::Direction_Changed:
                SetSheetDirection(i_message.m_receiver, (Direction) i_message.m_int);
                break;
        }
    }
}

// Existing gameplay calls continue working.
void S_Renderer::Render(Window *window, unsigned int layer) {
    if (!window) {
        return;
    }

    sf::RenderTexture *scene = window->GetSceneTexture();
    Render(*scene, scene->getView(), layer);
}

void S_Renderer::Render(
    sf::RenderTarget &target,
    const sf::View &view,
    unsigned int layer
) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities) {
        return;
    }

    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();

    const sf::FloatRect visible(
        center.x - size.x * 0.5f,
        center.y - size.y * 0.5f,
        size.x,
        size.y
    );

    const sf::View previousView = target.getView();
    target.setView(view);

    for (EntityId entity: m_entities) {
        auto *position = entities->GetComponent<C_Position>(
            entity, Component::Position);

        auto *component = entities->GetComponent<C_SpriteSheet>(
            entity, Component::SpriteSheet);

        if (!position) { continue; }
        SpriteSheet *sheet = component ? component->GetSpriteSheet() : nullptr;
        bool useParts = true;
        bool rendered = false;
#ifdef GAMELL_ENABLE_3D
        auto *model = entities->GetComponent<C_Model3D>(entity, Component::Model3D);
        if (model && model->enabled && model->pose) {
            if (position->getElevation() != layer ||
                !visible.intersects(model->style.bounds(position->GetPosition()))) { continue; }
            if (m_contactShadows && model->shadow > 0) {
                DrawContactShadow(target, position->GetPosition() + model->style.offset,
                                  model->style.scale * model->shadow);
            }
            rendered = DrawModel(target, position->GetPosition(), model->style, model->draws());
            if (rendered && model->debug) { model->debugDraw(target, position->GetPosition()); }
        }
#endif
        if (!rendered) {
            if (!sheet || !visible.intersects(sheet->GetSprite()->getGlobalBounds())) { continue; }
            auto *interaction = entities->GetComponent<C_Interactable>(entity, Component::Interactable);
            const bool door = interaction && interaction->GetType() == InteractionType::Door;
            if (door) { useParts = !interaction->GetDoorOpened(); }
            if (m_contactShadows && position->getElevation() == layer && !door) {
                if (auto *body = entities->GetComponent<C_Collidable>(entity, Component::Collidable)) {
                    const auto box = body->GetCollidable();
                    DrawContactShadow(target, {box.left + box.width * 0.5f, box.top + box.height - 1.f},
                                      box.width * 0.62f);
                }
            }
            sheet->DrawOnLayer(target, position->getElevation(), layer, useParts);
        }
        auto *collidable = entities->GetComponent<C_Collidable>(entity, Component::Collidable);
        auto *health = entities->GetComponent<C_HP>(entity, Component::HP);
        //for rendering hitboxes
        if (!collidable) { continue; }
        if (m_showHitBox && layer == position->getElevation()) {
            auto outline = [&](const sf::FloatRect &bounds) {
                if (bounds.width <= 0 || bounds.height <= 0) { return; }
                m_AABB.setSize(bounds.getSize());
                m_AABB.setPosition(bounds.getPosition());
                m_AABB.setFillColor(sf::Color::Transparent);
                m_AABB.setOutlineColor(sf::Color::Red);
                m_AABB.setOutlineThickness(2.f);
                target.draw(m_AABB);
            };
            if (!useParts) {
                for (const auto &post: sheet->OpenDoorPosts(position->GetPosition())) { outline(post); }
            } else { outline(collidable->GetCollidable()); }
        }
        if (!health) { continue; }
        if (m_showHealthBar && layer == position->getElevation()) {
            sf::RectangleShape *hp = health->GetHealthBar();
            hp->setPosition(position->GetPosition().x - 30, position->GetPosition().y - 40.f);
            target.draw(*hp);
        }
        C_Weapon *weapon = m_systemMgr->GetEntityManager()->
                GetComponent<C_Weapon>(entity, Component::Weapon);
        if (!weapon) { continue; }
        C_State *state = m_systemMgr->GetEntityManager()->
                GetComponent<C_State>(entity, Component::State);
        if (!state) { continue; }
        if ((state->GetState() == EntityState::Targeting ||
             state->GetState() == EntityState::Targeting_Run)
            && layer == position->getElevation() &&
            weapon->GetWeaponEquiped()) {
            SharedContext *ctx = m_systemMgr->GetSharedContext();
            if (!ctx || !ctx->m_eventManager || !ctx->m_wind) { continue; }
            sf::Vector2i mousePxPos = ctx->m_eventManager->GetMousePos(ctx->m_wind->GetRenderWindow());
            sf::Vector2f mousePos = ctx->m_wind->GetRenderWindow()->mapPixelToCoords(
                mousePxPos, *ctx->m_wind->GetGameView());
            mousePos.x -= weapon->GetAimSize() / 2;
            mousePos.y -= weapon->GetAimSize() / 2;
            weapon->GetAim()->setPosition(mousePos);
            // The reticle itself is drawn by State_Game::DrawOverlay, in screen space,
            // so lighting and post-processing do not dim it.
        }
    }

    target.setView(previousView);
}

void S_Renderer::LoadMaterial(const std::string &i_materialName) {
}

void S_Renderer::LoadMaterials() {
}

void S_Renderer::DebugMode() {
    ToggleHitBox();
    ToggleHealthBar();
}

void S_Renderer::ToggleHitBox() {
    m_showHitBox = !m_showHitBox;
}

void S_Renderer::ToggleHealthBar() {
    m_showHealthBar = !m_showHealthBar;
}


bool &S_Renderer::GetShowHitBox() {
    return m_showHitBox;
}

bool &S_Renderer::GetShowHealthBar() {
    return m_showHealthBar;
}

void S_Renderer::SetSheetDirection(const EntityId &i_entity, const Direction &i_dir) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities->HasComponent(i_entity, Component::SpriteSheet)) {
        return;
    }
    C_SpriteSheet *sheet = entities->GetComponent<C_SpriteSheet>(i_entity, Component::SpriteSheet);
    sheet->GetSpriteSheet()->SetSpriteDir(i_dir);
}

void S_Renderer::SortDrawables() {
    EntityManagerNew *entityMgr = m_systemMgr->GetEntityManager();
    std::sort(m_entities.begin(), m_entities.end(), [entityMgr](unsigned int i_1, unsigned int i_2) {
        auto pos1 = entityMgr->GetComponent<C_Position>(i_1, Component::Position);
        auto pos2 = entityMgr->GetComponent<C_Position>(i_2, Component::Position);
        if (pos1->getElevation() == pos2->getElevation()) {
            return pos1->GetPosition().y < pos2->GetPosition().y;
        }
        return pos1->getElevation() < pos2->getElevation();
    });
}

void S_Renderer::DrawContactShadow(sf::RenderTarget &i_target, sf::Vector2f i_feet, float i_radiusX) {
    if (i_radiusX <= 0.f) { return; }
    constexpr int segments = 20;
    const float radiusY = i_radiusX * 0.32f;
    m_shadow.setPrimitiveType(sf::TriangleFan);
    m_shadow.resize(segments + 2);
    m_shadow[0] = sf::Vertex(i_feet, sf::Color(0, 0, 0, 120));
    for (int i = 0; i <= segments; ++i) {
        const float angle = 6.2831853f * static_cast<float>(i) / segments;
        m_shadow[i + 1] = sf::Vertex(i_feet + sf::Vector2f(std::cos(angle) * i_radiusX, std::sin(angle) * radiusY),
                                     sf::Color(0, 0, 0, 0));
    }
    i_target.draw(m_shadow, sf::BlendAlpha);
}

#ifdef GAMELL_ENABLE_3D
bool S_Renderer::DrawModel(sf::RenderTarget &target, sf::Vector2f anchor, const model3d::Style &style,
                           const std::vector<model3d::Draw> &parts) {
    return m_models.draw(target, anchor, style, parts);
}
#endif
