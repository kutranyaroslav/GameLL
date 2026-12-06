#include "S_Lighting.h"
#include "C_Position.h"
#include "C_LightSource.h"
#include "SystemManager.h"
#include "S_Weapon.h"
#include "Ballistics.h"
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
    req.Clear();

    m_fan.setPrimitiveType(sf::TriangleFan);
    m_fan.resize(LIGHT_SEGMENTS + 2);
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

void S_Lighting::Render(Window *i_wind) {
    if (!i_wind) { return; }
    sf::RenderTexture *lightmap = i_wind->GetLightmapTexture();
    sf::RenderTexture *scene = i_wind->GetSceneTexture();
    if (!lightmap || !scene) { return; }
    if (lightmap->getSize().x == 0 || lightmap->getSize().y == 0) { return; }

    // Ambient first: everything the lights miss keeps this much of its colour.
    lightmap->clear(m_ambient);
    // Lights are placed in world coordinates, so the map has to be looking at
    // the same part of the world the scene is.
    lightmap->setView(scene->getView());

    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities) {
        lightmap->display();
        return;
    }

    for (auto &entity: m_entities) {
        C_Position *position = entities->GetComponent<C_Position>(entity, Component::Position);
        C_LightSource *light = entities->GetComponent<C_LightSource>(entity, Component::LightSource);
        if (!position || !light) { continue; }

        const sf::Vector2f centre = position->GetPosition() + light->GetOffset();
        const float radius = light->GetRadius();
        if (radius <= 0.f) { continue; }

        const sf::Color base = light->GetColour();
        const float intensity = light->GetIntensity() < 0.f ? 0.f : light->GetIntensity();
        const float peak = intensity > 1.f ? 1.f : intensity;
        sf::Color hot(
            static_cast<sf::Uint8>(base.r * peak),
            static_cast<sf::Uint8>(base.g * peak),
            static_cast<sf::Uint8>(base.b * peak));
        DrawLight(*lightmap, centre, radius, hot);
    }

    // Muzzle flashes light their surroundings, and tracers and sparks glow by
    // themselves instead of being darkened by the multiply.
    if (auto *weapons = m_systemMgr->GetSystem<S_Weapon>(System::Weapon)) {
        m_transient.clear();
        weapons->GetEffects().CollectLights(m_transient);
        for (const auto &light: m_transient) {
            const float strength = light.m_color.a / 255.f;
            DrawLight(*lightmap, light.m_position, light.m_radius,
                      sf::Color(static_cast<sf::Uint8>(light.m_color.r * strength),
                                static_cast<sf::Uint8>(light.m_color.g * strength),
                                static_cast<sf::Uint8>(light.m_color.b * strength)));
        }
        weapons->GetEffects().RenderEmissive(*lightmap);
    }
    DrawFlashlight(*lightmap, std::min(0.1f, m_frameClock.restart().asSeconds()));

    lightmap->display();
}

void S_Lighting::DrawLight(sf::RenderTarget &i_lightmap, sf::Vector2f i_centre, float i_radius, sf::Color i_hot,
                           float i_direction, float i_arc) {
    constexpr float tau = 6.2831853f;
    SharedContext *context = m_systemMgr->GetSharedContext();
    Map *map = m_shadows && context && context->m_world ? context->m_world->GetCurrentMap() : nullptr;
    Ballistics::SolidTileQuery solid;
    sf::FloatRect inside;
    const int cellX = static_cast<int>(std::floor(i_centre.x / Sheet::Tile_Size));
    const int cellY = static_cast<int>(std::floor(i_centre.y / Sheet::Tile_Size));
    // A light inside a wall (a lamp placed on one) shines as before rather than not at all.
    if (map && !map->SolidTileBounds(cellX, cellY, inside)) {
        solid = [map](int x, int y, sf::FloatRect &o_bounds) { return map->SolidTileBounds(x, y, o_bounds); };
    }
    const bool cone = i_arc < tau - 1e-4f;
    const std::vector<sf::Vector2f> outline = Ballistics::LightOutline(
        i_centre, i_radius, static_cast<float>(Sheet::Tile_Size), solid, 96, i_direction, i_arc);
    if (outline.empty()) { return; }

    const auto shade = [&](sf::Vector2f i_point) {
        const sf::Vector2f to = i_point - i_centre;
        const float distance = std::sqrt(to.x * to.x + to.y * to.y);
        float strength = std::max(0.f, 1.f - distance / i_radius);
        if (cone && distance > 0.001f) {
            // Soft edges like a real flashlight: full strength in the middle, a smooth
            // fade over the outer 60% of the cone.
            float offset = std::atan2(to.y, to.x) - i_direction;
            offset = std::fmod(offset + tau * 1.5f, tau) - tau * 0.5f;
            const float edge = std::clamp((i_arc * 0.5f - std::abs(offset)) / (i_arc * 0.5f * 0.6f), 0.f, 1.f);
            strength *= edge * edge * (3.f - 2.f * edge);
        }
        return sf::Vertex(i_point, sf::Color(i_hot.r, i_hot.g, i_hot.b, static_cast<sf::Uint8>(i_hot.a * strength)));
    };
    // Rings along every ray, so both the distance fade and a cone's edge fade are
    // shaded across the whole shape, not just at its rim.
    constexpr float rings[] = {0.f, 0.15f, 0.4f, 0.7f, 1.f};
    const std::size_t count = outline.size();
    const std::size_t spans = cone ? count - 1 : count;
    m_shape.clear();
    m_shape.setPrimitiveType(sf::Triangles);
    for (std::size_t i = 0; i < spans; ++i) {
        const sf::Vector2f a = outline[i], b = outline[(i + 1) % count];
        for (std::size_t r = 0; r + 1 < std::size(rings); ++r) {
            const sf::Vector2f a0 = i_centre + (a - i_centre) * rings[r], a1 = i_centre + (a - i_centre) * rings[r + 1];
            const sf::Vector2f b0 = i_centre + (b - i_centre) * rings[r], b1 = i_centre + (b - i_centre) * rings[r + 1];
            // The centre of a cone takes the shade of a point just in front of it, so the
            // edge fade reaches all the way in; an all-round light is hot at its centre.
            const sf::Color centre = cone ? shade(i_centre + (a + b - i_centre * 2.f) * 0.02f).color : i_hot;
            const sf::Vertex va0 = r == 0 ? sf::Vertex(i_centre, centre) : shade(a0);
            const sf::Vertex vb0 = r == 0 ? va0 : shade(b0);
            const sf::Vertex va1 = shade(a1), vb1 = shade(b1);
            m_shape.append(va0);
            m_shape.append(va1);
            m_shape.append(vb1);
            if (r > 0) {
                m_shape.append(va0);
                m_shape.append(vb1);
                m_shape.append(vb0);
            }
        }
    }
    // Additive so overlapping lights build up instead of replacing.
    i_lightmap.draw(m_shape, sf::BlendAdd);
}

void S_Lighting::DrawFlashlight(sf::RenderTarget &i_lightmap, float i_dT) {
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
        DrawLight(i_lightmap, position->GetPosition() + forward * 6.f, 300.f, sf::Color(255, 240, 214, 230),
                  m_flashlightAngle, 0.95f);
        return;
    }
}
