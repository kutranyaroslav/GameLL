#include "dev/Profiler.h"
#include "CombatEffects.h"

#include <algorithm>
#include <cmath>

namespace {
    constexpr float Pi = 3.14159265f;

    sf::Color WithAlpha(sf::Color i_color, float i_alpha) {
        i_color.a = static_cast<sf::Uint8>(std::clamp(i_alpha, 0.f, 1.f) * 255.f);
        return i_color;
    }

    // A quad from a to b, i_width wide, as two triangles.
    void Strip(sf::VertexArray &o_vertices, sf::Vector2f a, sf::Vector2f b, float i_width, sf::Color i_colorA,
               sf::Color i_colorB) {
        sf::Vector2f along = b - a;
        const float length = std::sqrt(along.x * along.x + along.y * along.y);
        if (length <= 0.001f) { return; }
        const sf::Vector2f side(-along.y / length * i_width * 0.5f, along.x / length * i_width * 0.5f);
        const sf::Vertex a1(a + side, i_colorA), a2(a - side, i_colorA), b1(b + side, i_colorB), b2(b - side, i_colorB);
        o_vertices.append(a1);
        o_vertices.append(a2);
        o_vertices.append(b1);
        o_vertices.append(b1);
        o_vertices.append(a2);
        o_vertices.append(b2);
    }

    void Disc(sf::VertexArray &o_vertices, sf::Vector2f i_centre, float i_radius, sf::Color i_inner, sf::Color i_outer,
              int i_segments = 8) {
        for (int i = 0; i < i_segments; ++i) {
            const float a0 = 2.f * Pi * static_cast<float>(i) / static_cast<float>(i_segments);
            const float a1 = 2.f * Pi * static_cast<float>(i + 1) / static_cast<float>(i_segments);
            o_vertices.append(sf::Vertex(i_centre, i_inner));
            o_vertices.append(sf::Vertex(i_centre + sf::Vector2f(std::cos(a0), std::sin(a0)) * i_radius, i_outer));
            o_vertices.append(sf::Vertex(i_centre + sf::Vector2f(std::cos(a1), std::sin(a1)) * i_radius, i_outer));
        }
    }
}

CombatEffects::CombatEffects() : m_rng(std::random_device{}()) {
}

float CombatEffects::Random(float i_min, float i_max) {
    return std::uniform_real_distribution<float>(i_min, i_max)(m_rng);
}

void CombatEffects::AddShot(sf::Vector2f i_muzzle, sf::Vector2f i_end, sf::Color i_tracer, float i_flashStrength) {
    if (m_tracers.size() >= MaxTracers) { m_tracers.erase(m_tracers.begin()); }
    m_tracers.push_back({i_muzzle, i_end, i_tracer});
    AddFlash(i_muzzle, i_end - i_muzzle, i_flashStrength);
}

void CombatEffects::AddFlash(sf::Vector2f position, sf::Vector2f direction, float strength) {
    if (strength <= 0.f) return;
    if (m_flashes.size() >= 16) m_flashes.erase(m_flashes.begin());
    m_flashes.push_back({position, std::atan2(direction.y, direction.x), strength});
}

void CombatEffects::AddImpact(sf::Vector2f i_point, sf::Vector2f i_normal, Impact i_kind) {
    if (i_kind == Impact::None) { return; }
    const float base = (i_normal.x == 0.f && i_normal.y == 0.f) ? Random(0.f, 2.f * Pi) : std::atan2(i_normal.y, i_normal.x);
    const bool wall = i_kind == Impact::Wall;
    const int count = wall ? 9 : 12;
    for (int i = 0; i < count && m_sparks.size() < MaxSparks; ++i) {
        Spark spark;
        const float angle = base + Random(-1.1f, 1.1f);
        const float speed = wall ? Random(70.f, 190.f) : Random(25.f, 95.f);
        spark.m_position = i_point;
        spark.m_velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed;
        spark.m_glows = wall && i < 6;
        spark.m_color = spark.m_glows ? sf::Color(255, static_cast<sf::Uint8>(Random(150.f, 220.f)), 90)
                                      : (wall ? sf::Color(120, 116, 108) : sf::Color(110, 8, 10));
        spark.m_life = wall ? Random(0.12f, 0.3f) : Random(0.25f, 0.55f);
        spark.m_size = wall ? Random(0.8f, 1.5f) : Random(1.f, 2.2f);
        m_sparks.push_back(spark);
    }
    if (m_decals.size() >= MaxDecals) { m_decals.erase(m_decals.begin()); }
    if (wall) {
        m_decals.push_back({i_point, sf::Color(18, 16, 14), 0.f, 14.f, 1.6f});
    } else {
        m_decals.push_back({i_point + sf::Vector2f(Random(-3.f, 3.f), Random(-3.f, 3.f)), sf::Color(70, 4, 6), 0.f,
                            20.f, Random(3.f, 5.5f)});
    }
}

void CombatEffects::AddExplosion(sf::Vector2f i_point, float i_radius) {
    if (m_blasts.size() >= 8) { m_blasts.erase(m_blasts.begin()); }
    m_blasts.push_back({i_point, i_radius});
    for (int i = 0; i < 46 && m_sparks.size() < MaxSparks; ++i) {
        Spark spark;
        const float angle = Random(0.f, 2.f * Pi);
        const bool glows = i < 30;
        const float speed = glows ? Random(120.f, 340.f) : Random(40.f, 160.f);
        spark.m_position = i_point;
        spark.m_velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * speed;
        spark.m_glows = glows;
        spark.m_color = glows ? sf::Color(255, static_cast<sf::Uint8>(Random(120.f, 210.f)), 60) : sf::Color(40, 36, 32);
        spark.m_life = glows ? Random(0.2f, 0.55f) : Random(0.4f, 0.9f);
        spark.m_size = glows ? Random(1.f, 2.f) : Random(1.2f, 2.6f);
        m_sparks.push_back(spark);
    }
    for (int i = 0; i < 16 && m_smoke.size() < MaxSmoke; ++i) {
        const float angle = Random(0.f, 2.f * Pi);
        Smoke smoke;
        smoke.m_position = i_point + sf::Vector2f(std::cos(angle), std::sin(angle)) * Random(0.f, i_radius * 0.25f);
        smoke.m_velocity = sf::Vector2f(std::cos(angle), std::sin(angle)) * Random(8.f, 30.f) + sf::Vector2f(0.f, -10.f);
        smoke.m_life = Random(1.4f, 2.6f);
        smoke.m_startSize = Random(6.f, 12.f);
        smoke.m_endSize = Random(22.f, 40.f);
        m_smoke.push_back(smoke);
    }
    if (m_decals.size() >= MaxDecals) { m_decals.erase(m_decals.begin()); }
    m_decals.push_back({i_point, sf::Color(14, 11, 9), 0.f, 40.f, i_radius * 0.28f});
}

void CombatEffects::AddLight(sf::Vector2f i_position, float i_radius, sf::Color i_color) {
    m_frameLights.push_back({i_position, i_radius, i_color});
}

void CombatEffects::Update(float i_dT) {
    GAMELL_PROFILE_SCOPE("CombatEffects::Update");
    m_frameLights.clear();
    if (i_dT <= 0.f) { return; }
    for (auto &blast: m_blasts) { blast.m_age += i_dT; }
    for (auto &smoke: m_smoke) {
        smoke.m_age += i_dT;
        smoke.m_position += smoke.m_velocity * i_dT;
        smoke.m_velocity *= std::pow(0.3f, i_dT);
    }
    m_blasts.erase(std::remove_if(m_blasts.begin(), m_blasts.end(),
                                  [](const Blast &b) { return b.m_age >= BlastLife; }), m_blasts.end());
    m_smoke.erase(std::remove_if(m_smoke.begin(), m_smoke.end(),
                                 [](const Smoke &s) { return s.m_age >= s.m_life; }), m_smoke.end());
    for (auto &tracer: m_tracers) { tracer.m_age += i_dT; }
    for (auto &flash: m_flashes) { flash.m_age += i_dT; }
    for (auto &decal: m_decals) { decal.m_age += i_dT; }
    const float drag = std::pow(0.02f, i_dT); // sparks lose most of their speed within a second
    for (auto &spark: m_sparks) {
        spark.m_age += i_dT;
        spark.m_position += spark.m_velocity * i_dT;
        spark.m_velocity *= drag;
    }
    m_tracers.erase(std::remove_if(m_tracers.begin(), m_tracers.end(),
                                   [](const Tracer &t) { return t.m_age >= TracerLife; }), m_tracers.end());
    m_flashes.erase(std::remove_if(m_flashes.begin(), m_flashes.end(),
                                   [](const Flash &f) { return f.m_age >= FlashLife; }), m_flashes.end());
    m_sparks.erase(std::remove_if(m_sparks.begin(), m_sparks.end(),
                                  [](const Spark &s) { return s.m_age >= s.m_life; }), m_sparks.end());
    m_decals.erase(std::remove_if(m_decals.begin(), m_decals.end(),
                                  [](const Decal &d) { return d.m_age >= d.m_life; }), m_decals.end());
}

void CombatEffects::BuildGlow(sf::VertexArray &o_vertices) const {
    o_vertices.clear();
    for (const auto &tracer: m_tracers) {
        const float fade = 1.f - tracer.m_age / TracerLife;
        // A faint line for the whole path and a bright streak racing toward the impact.
        Strip(o_vertices, tracer.m_start, tracer.m_end, 1.2f, WithAlpha(tracer.m_color, 0.f),
              WithAlpha(tracer.m_color, 0.55f * fade));
        const float head = std::min(1.f, tracer.m_age / TracerLife * 1.6f + 0.25f);
        const float tail = std::max(0.f, head - 0.22f);
        const sf::Vector2f path = tracer.m_end - tracer.m_start;
        Strip(o_vertices, tracer.m_start + path * tail, tracer.m_start + path * head, 1.8f,
              WithAlpha(tracer.m_color, 0.f), WithAlpha(sf::Color(255, 250, 235), fade));
    }
    for (const auto &flash: m_flashes) {
        const float fade = 1.f - flash.m_age / FlashLife;
        const float length = 9.f * flash.m_strength;
        const sf::Vector2f forward(std::cos(flash.m_angle), std::sin(flash.m_angle));
        const sf::Vector2f side(-forward.y, forward.x);
        const sf::Color core = WithAlpha(sf::Color(255, 244, 200), fade), edge = WithAlpha(sf::Color(255, 150, 60), 0.f);
        // A short cone forward plus two smaller petals: reads as a flash at this scale.
        o_vertices.append(sf::Vertex(flash.m_position, core));
        o_vertices.append(sf::Vertex(flash.m_position + forward * length + side * length * 0.35f, edge));
        o_vertices.append(sf::Vertex(flash.m_position + forward * length - side * length * 0.35f, edge));
        for (float petal: {1.f, -1.f}) {
            o_vertices.append(sf::Vertex(flash.m_position, core));
            o_vertices.append(sf::Vertex(flash.m_position + (forward * 0.4f + side * petal) * length * 0.45f, edge));
            o_vertices.append(sf::Vertex(flash.m_position + forward * length * 0.5f, edge));
        }
        Disc(o_vertices, flash.m_position, 3.f * flash.m_strength, core, edge);
    }
    for (const auto &blast: m_blasts) {
        const float t = blast.m_age / BlastLife;
        const float fade = (1.f - t) * (1.f - t);
        Disc(o_vertices, blast.m_position, blast.m_radius * (0.25f + 0.45f * t),
             WithAlpha(sf::Color(255, 236, 190), fade), WithAlpha(sf::Color(255, 120, 40), 0.f), 16);
    }
    for (const auto &spark: m_sparks) {
        if (!spark.m_glows) { continue; }
        const float fade = 1.f - spark.m_age / spark.m_life;
        const sf::Vector2f tail = spark.m_position - spark.m_velocity * 0.03f;
        Strip(o_vertices, tail, spark.m_position, spark.m_size, WithAlpha(spark.m_color, 0.f), WithAlpha(spark.m_color, fade));
    }
}

void CombatEffects::Render(sf::RenderTarget &i_target) {
    GAMELL_PROFILE_SCOPE("CombatEffects::Render");
    m_solid.clear();
    for (const auto &decal: m_decals) {
        const float fade = std::min(1.f, (decal.m_life - decal.m_age) / 2.f); // fades over its last 2 s
        Disc(m_solid, decal.m_position, decal.m_size, WithAlpha(decal.m_color, 0.85f * fade),
             WithAlpha(decal.m_color, 0.f), 10);
    }
    for (const auto &spark: m_sparks) {
        if (spark.m_glows) { continue; }
        const float fade = 1.f - spark.m_age / spark.m_life;
        Disc(m_solid, spark.m_position, spark.m_size, WithAlpha(spark.m_color, 0.9f * fade),
             WithAlpha(spark.m_color, 0.f), 6);
    }
    for (const auto &smoke: m_smoke) {
        const float t = smoke.m_age / smoke.m_life;
        const float alpha = 0.5f * (1.f - t) * std::min(1.f, smoke.m_age * 6.f);
        Disc(m_solid, smoke.m_position, smoke.m_startSize + (smoke.m_endSize - smoke.m_startSize) * t,
             WithAlpha(sf::Color(70, 68, 64), alpha), WithAlpha(sf::Color(70, 68, 64), 0.f), 12);
    }
    if (m_solid.getVertexCount()) { i_target.draw(m_solid, sf::BlendAlpha); }
    BuildGlow(m_glow);
    if (m_glow.getVertexCount()) { i_target.draw(m_glow, sf::BlendAdd); }
}

void CombatEffects::RenderEmissive(sf::RenderTarget &i_lightmap) {
    GAMELL_PROFILE_SCOPE("CombatEffects::RenderEmissive");
    BuildGlow(m_glow);
    if (m_glow.getVertexCount()) { i_lightmap.draw(m_glow, sf::BlendAdd); }
}

void CombatEffects::CollectLights(std::vector<Light> &o_lights) const {
    for (const auto &blast: m_blasts) {
        const float fade = 1.f - blast.m_age / BlastLife;
        o_lights.push_back({blast.m_position, blast.m_radius * 2.6f,
                            sf::Color(255, 190, 110, static_cast<sf::Uint8>(255.f * fade))});
    }
    o_lights.insert(o_lights.end(), m_frameLights.begin(), m_frameLights.end());
    for (const auto &flash: m_flashes) {
        const float fade = 1.f - flash.m_age / FlashLife;
        o_lights.push_back({flash.m_position, 110.f * flash.m_strength,
                            sf::Color(255, 196, 120, static_cast<sf::Uint8>(220.f * fade))});
    }
}
