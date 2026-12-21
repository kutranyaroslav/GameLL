#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "S_Particles.h"
#include "C_Position.h"
#include "C_Particles.h"
#include "SystemManager.h"
#include <cmath>
#include <algorithm>

namespace {
    const float PI = 3.14159265f;
}

S_Particles::S_Particles(SystemManager *i_systemMgr) : S_Base(System::Particles, i_systemMgr), m_rng(20260906u) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Position);
    req.turnOnBit((unsigned int) Component::Particles);
    m_requiredComponents.push_back(req);
    req.Clear();

    m_quads.setPrimitiveType(sf::Quads);
}

S_Particles::~S_Particles() {
}

void S_Particles::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_Particles::LoadMaterial(const std::string &i_materialName) {
}

void S_Particles::LoadMaterials() {
}

float S_Particles::Range(float i_min, float i_max) {
    std::uniform_real_distribution<float> dist(i_min, i_max);
    return dist(m_rng);
}

void S_Particles::Update(float i_dT) {
    GAMELL_PROFILE_SCOPE("Particles / age and spawn");
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities) { return; }
    if (i_dT <= 0.f) { return; }

    for (auto &entity: m_entities) {
        C_Position *position = entities->GetComponent<C_Position>(entity, Component::Position);
        C_Particles *emitter = entities->GetComponent<C_Particles>(entity, Component::Particles);
        if (!position || !emitter) { continue; }

        std::vector<C_Particles::Particle> &pool = emitter->GetParticles();

        // Age first, then spawn, so a particle created this frame gets its full
        // lifetime rather than one frame less.
        for (size_t i = 0; i < pool.size();) {
            pool[i].life -= i_dT;
            if (pool[i].life <= 0.f) {
                // Order does not matter, so fill the hole from the back rather
                // than shifting everything down.
                pool[i] = pool.back();
                pool.pop_back();
                continue;
            }
            pool[i].position += pool[i].velocity * i_dT;
            ++i;
        }

        float &carry = emitter->GetAccumulator();
        carry += emitter->GetRate() * i_dT;
        while (carry >= 1.f) {
            carry -= 1.f;
            if (pool.size() >= MAX_PER_EMITTER) { break; }

            // Centred on straight up, which is negative Y in screen space.
            const float half = emitter->GetSpread() * 0.5f;
            const float angle = (-90.f + Range(-half, half)) * PI / 180.f;
            const float speed = emitter->GetSpeed() * Range(0.6f, 1.f);

            C_Particles::Particle p;
            p.position = position->GetPosition();
            p.velocity = sf::Vector2f(std::cos(angle) * speed, std::sin(angle) * speed);
            p.maxLife = emitter->GetLifetime() * Range(0.7f, 1.f);
            p.life = p.maxLife;
            pool.push_back(p);
        }
    }
}

void S_Particles::Render(Window *i_wind) {
    GAMELL_PROFILE_SCOPE("S_Particles::Render");
    if (!i_wind) { return; }
    sf::RenderTexture *scene = i_wind->GetSceneTexture();
    if (!scene || scene->getSize().x == 0) { return; }

    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities) { return; }

    m_quads.clear();
    const auto &view = scene->getView();
    const float a = view.getRotation() * PI / 180.f;
    const float c = std::abs(std::cos(a)), s = std::abs(std::sin(a));
    const auto h = view.getSize() * .5f;
    const sf::Vector2f extent(c*h.x+s*h.y,s*h.x+c*h.y);
    const auto lo = view.getCenter()-extent, hi = view.getCenter()+extent;
    {
        GAMELL_PROFILE_SCOPE("Particles / prepare vertices");
        for (auto entity : m_entities) {
            auto *emitter = entities->GetComponent<C_Particles>(entity, Component::Particles);
            if (!emitter) { continue; }
            const auto &pool = emitter->GetParticles();
            GAMELL_PROFILE_COUNT(particles, pool.size());
            const sf::Color base = emitter->GetColour();
            const float half = std::abs(emitter->GetSize())*.5f;
            for (const auto &p : pool) {
                const auto pos = p.position;
                if (pos.x+half < lo.x || pos.x-half > hi.x || pos.y+half < lo.y || pos.y-half > hi.y) { continue; }
                const float t = p.maxLife > 0 ? std::clamp(p.life/p.maxLife,0.f,1.f) : 0.f;
                const sf::Color color(base.r,base.g,base.b,sf::Uint8(255*t));
                m_quads.append({{pos.x-half,pos.y-half},color});
                m_quads.append({{pos.x+half,pos.y-half},color});
                m_quads.append({{pos.x+half,pos.y+half},color});
                m_quads.append({{pos.x-half,pos.y+half},color});
            }
        }
    }
    if (m_quads.getVertexCount()) {
        GAMELL_PROFILE_GPU("GPU / Particles");
        GAMELL_PROFILE_COUNT(particleDraws, 1);
        GAMELL_PROFILE_COUNT(visibleParticles, m_quads.getVertexCount()/4);
        GAMELL_PROFILE_COUNT(vertices, m_quads.getVertexCount());
        scene->draw(m_quads,sf::BlendAdd);
    }
}
