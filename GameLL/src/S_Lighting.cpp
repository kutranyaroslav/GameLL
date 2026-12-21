#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "S_Lighting.h"
#include "C_Position.h"
#include "C_LightSource.h"
#include "SystemManager.h"
#include "S_Weapon.h"
#include "S_Interaction.h"
#include "C_Interactable.h"
#include "C_Collidable.h"
#include <chrono>
#include "C_Movable.h"
#include "C_State.h"
#include "C_Type.h"
#include "C_Weapon.h"
#include "Map.h"
#include "World.h"
#include <algorithm>
#include <iterator>
#include <cmath>

S_Lighting::S_Lighting(SystemManager *i_systemMgr) : S_Base(System::Lighting, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Position);
    req.turnOnBit((unsigned int) Component::LightSource);
    m_requiredComponents.push_back(req);
}

S_Lighting::~S_Lighting() {
}

void S_Lighting::Update(float i_dT) {
}

void S_Lighting::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_Lighting::LoadMaterial(const std::string &i_materialName) {
}

void S_Lighting::LoadMaterials() {
}

namespace {
    sf::FloatRect ViewBounds(const sf::View &view) {
        const float radians = view.getRotation() * Lighting::Tau / 360.f;
        const float c = std::abs(std::cos(radians)), s = std::abs(std::sin(radians));
        const auto size = view.getSize();
        const sf::Vector2f extent(c*size.x + s*size.y, c*size.y + s*size.x);
        return {view.getCenter() - extent * .5f, extent};
    }
}

void S_Lighting::CollectOccluders(Lighting::Field &field) {
    GAMELL_PROFILE_SCOPE("Shadows / Collect Occluders");
    m_dynamic.clear();
    auto *interaction = m_systemMgr->GetSystem<S_Interaction>(System::Interaction);
    auto *entities = m_systemMgr->GetEntityManager();
    if (interaction && entities) {
        for (auto id : interaction->GetEntities()) {
            auto *actor = entities->GetComponent<C_Interactable>(id, Component::Interactable);
            if (!actor) { continue; }
            const auto &material = actor->Shadow();
            const bool door = actor->GetType() == InteractionType::Door;
            if (door && actor->GetDoorOpened()) { continue; }
            if (material.policy == Lighting::Policy::Explicit) {
                if (auto *pos = entities->GetComponent<C_Position>(id, Component::Position)) {
                    material.Append(m_dynamic, pos->GetPosition(), false, {}, (Lighting::Id(1) << 63) | id);
                }
            } else if (door && material.policy == Lighting::Policy::Legacy) {
                if (auto *body = entities->GetComponent<C_Collidable>(id, Component::Collidable)) {
                    m_dynamic.push_back({body->GetCollidable()});
                }
            }
        }
    }
    field.ReplaceDynamic(m_dynamic);
}

void S_Lighting::CollectLights() {
    GAMELL_PROFILE_SCOPE("Lighting / Collect Lights");
    auto *entities = m_systemMgr->GetEntityManager();
    m_lights.clear();
    if (!entities) { return; }
    for (auto id : m_entities) {
        auto *pos = entities->GetComponent<C_Position>(id, Component::Position);
        auto *source = entities->GetComponent<C_LightSource>(id, Component::LightSource);
        if (!pos || !source) { continue; }
        auto hot = source->GetColour();
        const float peak = source->Enabled() && source->GetIntensity() > 0
            ? std::min(source->GetIntensity(), 1.f) : 0.f;
        hot.a = static_cast<sf::Uint8>(hot.a * peak);
        m_lights.push_back({source->Key(), pos->GetPosition() + source->GetOffset(), source->GetRadius(),
                            hot, source->Angle(), source->Arc(), source->Shadows(),
                            entities->HasComponent(id, Component::Movable)});
    }
    if (auto *weapons = m_systemMgr->GetSystem<S_Weapon>(System::Weapon)) {
        GAMELL_PROFILE_SCOPE("Lighting / Transient Lights");
        m_transient.clear();
        weapons->GetEffects().CollectLights(m_transient);
        for (const auto &light : m_transient) {
            m_lights.push_back({0, light.m_position, light.m_radius, light.m_color});
        }
    }
    DrawFlashlight(std::min(.1f, m_frameClock.restart().asSeconds()));
}

void S_Lighting::Render(Window *window) {
    GAMELL_PROFILE_SCOPE("Lighting / Total");
    if (!window || !window->LightingEnabled()) { return; }
    auto *target = window->GetLightmapTexture();
    if (!target || !target->getSize().x || !target->getSize().y) { return; }
#ifdef TRACY_ENABLE
    const auto start = std::chrono::steady_clock::now();
#endif
    const auto mode = static_cast<Lighting::Overlay>(window->LightDebugMode());
    const auto &view = window->GetSceneTexture()->getView();
    target->setView(view);
    auto *ctx = m_systemMgr->GetSharedContext();
    Map *map = ctx && ctx->m_world ? ctx->m_world->GetCurrentMap() : nullptr;
    auto &field = map ? map->ShadowField() : m_empty;
    {
        GAMELL_PROFILE_SCOPE("Lighting / Occlusion Update");
        CollectOccluders(field);
#ifdef TRACY_ENABLE
        GAMELL_PROFILE_PLOT("Shadows / Occlusion Update ms", (std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - start).count()));
#endif
    }
    CollectLights();
    const bool mask = mode == Lighting::Overlay::Mask;
    const bool blockers = mode == Lighting::Overlay::Occluders;
    if (mask) {
        for (auto &light : m_lights) {
            if (light.hot.a && (light.hot.r || light.hot.g || light.hot.b)) { light.hot = sf::Color::White; }
        }
    }
    m_pipeline.Build(field, m_lights, ViewBounds(view), m_shadows, ctx ? ctx->m_jobs : nullptr);
    {
        GAMELL_PROFILE_SCOPE("Lighting / Lightmap");
        GAMELL_PROFILE_GPU("GPU / Lightmap");
        target->clear(mode == Lighting::Overlay::Emissive || mask || blockers
                      ? sf::Color::Black : m_ambient);
        if (!m_initialized) {
            m_renderer.Initialize(Utils::GetWorkingDirectory() + "Assets/Shaders/");
            m_initialized = true;
        }
        GAMELL_PROFILE_COUNT(targetSwitches, 1);
        if (mask) {
            GAMELL_PROFILE_SCOPE("Shadows / Mask Generation");
            // White vertices encode transmission alone, with no falloff or tint.
            for (const auto &batch : m_pipeline.Batches()) {
                target->draw(batch.triangles.data(), batch.triangles.size(), sf::Triangles, sf::BlendAdd);
                m_pipeline.RecordDraw();
            }
        } else if (blockers) {
            const auto viewRect = ViewBounds(view);
            for (const auto *shapes : {&field.Static(), &field.Dynamic()}) {
                for (const auto &s : *shapes) {
                    if (!viewRect.intersects(s.bounds)) { continue; }
                    sf::RectangleShape box(s.bounds.getSize());
                    box.setPosition(s.bounds.getPosition());
                    box.setFillColor(sf::Color(255,255,255,sf::Uint8(255 * (1 - s.transmission))));
                    target->draw(box);
                }
            }
        } else if (mode != Lighting::Overlay::Emissive) {
            m_renderer.Draw(*target, m_pipeline);
        }
        if (!mask && !blockers) {
            if (auto *weapons = m_systemMgr->GetSystem<S_Weapon>(System::Weapon)) {
                weapons->GetEffects().RenderEmissive(*target);
            }
        }
        window->FinishLightmap();
    }
    m_pipeline.Plot(field);
    GAMELL_PROFILE_COUNT(lightDraws, m_pipeline.Counters().draws);
    GAMELL_PROFILE_COUNT(vertices, m_pipeline.Counters().vertices);
    if (mode != Lighting::Overlay::Geometry) { field.Acknowledge(); }
#ifdef TRACY_ENABLE
    GAMELL_PROFILE_PLOT("Lighting / Frame Time", (std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count()));
#endif
}

void S_Lighting::DrawDebug(sf::RenderTarget &target, Map &map) {
    auto *ctx = m_systemMgr->GetSharedContext();
    if (!ctx || !ctx->m_wind) { return; }
    const auto mode = static_cast<Lighting::Overlay>(ctx->m_wind->LightDebugMode());
    if (mode == Lighting::Overlay::Collision || mode == Lighting::Overlay::Layers) {
        GAMELL_PROFILE_SCOPE("Map / Diagnostic tile outlines");
        const auto size = map.GetMapSize();
        if (!size.x || !size.y) { return; }
        const auto view = ViewBounds(target.getView());
        const sf::Color colors[] = {sf::Color::Blue, sf::Color::Cyan, sf::Color::Green,
                                    sf::Color::Yellow, sf::Color::Red, sf::Color::Magenta};
        for (const auto &entry : *map.GetTileMap()) {
            const auto *tile = entry.second;
            if (!tile || !tile->m_properties) { continue; }
            const auto &info = *tile->m_properties;
            const auto origin = sf::Vector2f(tile->m_cell) * float(Sheet::Tile_Size);
            sf::FloatRect rect;
            sf::Color color;
            if (mode == Lighting::Overlay::Collision) {
                if (!info.m_solid) { continue; }
                rect = info.GetCollisionBounds();
                rect.left += origin.x;
                rect.top += origin.y;
                color = sf::Color(255,160,50);
            } else {
                // Inset each visual layer so coincident placements stay distinguishable.
                const auto layer = entry.first / size.x / size.y;
                const float inset = 2.f * layer;
                const float side = Sheet::Tile_Size - 2*inset;
                rect = {origin.x+inset, origin.y+inset, side, side};
                color = colors[layer % std::size(colors)];
            }
            if (!view.intersects(rect)) { continue; }
            sf::RectangleShape outline(rect.getSize());
            outline.setPosition(rect.getPosition());
            outline.setOutlineThickness(-1);
            outline.setOutlineColor(color);
            outline.setFillColor(sf::Color::Transparent);
            target.draw(outline);
        }
        return;
    }
    if (mode != Lighting::Overlay::Geometry && mode != Lighting::Overlay::Visibility) { return; }
    auto &field = map.ShadowField();
    if (mode == Lighting::Overlay::Geometry) { CollectOccluders(field); }
    m_pipeline.DrawDebug(target, field, m_lights, ViewBounds(target.getView()), mode);
    field.Acknowledge();
}

void S_Lighting::DrawFlashlight(float i_dT) {
    GAMELL_PROFILE_SCOPE("S_Lighting::DrawFlashlight");
    if (!m_flashlightOn) { return; }
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (EntityId entity: m_entities) {
        auto *type = entities->GetComponent<C_Type>(entity, Component::Type);
        if (!type || type->GetType() != EntityType::Player) { continue; }
        auto *position = entities->GetComponent<C_Position>(entity, Component::Position);
        auto *movable = entities->GetComponent<C_Movable>(entity, Component::Movable);
        auto *state = entities->GetComponent<C_State>(entity, Component::State);
        if (!position || !movable) { return; }
        if (state && state->GetState() == EntityState::Dying) { return; }
        // Toward the reticle while aiming, otherwise the way the player faces.
        float target = static_cast<float>(static_cast<int>(movable->GetDirection())) * 0.78539816f;
        auto *weapon = entities->GetComponent<C_Weapon>(entity, Component::Weapon);
        const bool aiming = weapon && state && (state->GetState() == EntityState::Targeting ||
                                                state->GetState() == EntityState::Targeting_Run ||
                                                state->GetState() == EntityState::Attack_Gun);
        if (aiming) {
            const sf::RectangleShape *aim = weapon->GetAim();
            const sf::Vector2f to = aim->getTransform().transformPoint(aim->getSize() * 0.5f) - position->GetPosition();
            if (to.x != 0.f || to.y != 0.f) { target = std::atan2(to.y, to.x); }
        }
        // Turn smoothly, faster when aiming so the beam follows the reticle.
        constexpr float tau = 6.2831853f;
        float delta = std::fmod(target - m_flashlightAngle + tau * 1.5f, tau) - tau * 0.5f;
        const float rate = aiming ? 22.f : 9.f;
        m_flashlightAngle += delta * std::min(1.f, rate * i_dT);
        const sf::Vector2f forward(std::cos(m_flashlightAngle), std::sin(m_flashlightAngle));
        m_lights.push_back({Lighting::Id(1) << 63, position->GetPosition() + forward * 6.f, 300.f,
                            sf::Color(255, 240, 214, 230), m_flashlightAngle, 0.95f, true, true});
        return;
    }
}
