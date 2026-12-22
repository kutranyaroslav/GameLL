#pragma once
#include <SFML/Graphics.hpp>
#include <random>
#include <vector>

// Short-lived visuals for gunfire: tracers, muzzle flashes, sparks, blood and
// bullet holes. Pools are capped, so heavy fire costs a bounded amount.
class CombatEffects {
public:
    enum class Impact { None, Wall, Flesh };

    struct Light {
        sf::Vector2f m_position;
        float m_radius;
        sf::Color m_color;
    };

    CombatEffects();

    // A shot from i_muzzle to i_end (where it stopped, or its full range).
    void AddFlash(sf::Vector2f position, sf::Vector2f direction, float strength);
    void AddShot(sf::Vector2f i_muzzle, sf::Vector2f i_end, sf::Color i_tracer, float i_flashStrength);

    // A grenade blast: an expanding flash that lights the area, sparks, debris,
    // smoke and a scorch mark.
    void AddExplosion(sf::Vector2f i_point, float i_radius);

    // A light for this frame only (a grenade's blinking LED); cleared by Update.
    void AddLight(sf::Vector2f i_position, float i_radius, sf::Color i_color);

    std::size_t SmokeCount() const { return m_smoke.size(); }
    std::size_t BlastCount() const { return m_blasts.size(); }

    // Debris where a shot stopped; i_normal points out of the surface.
    void AddImpact(sf::Vector2f i_point, sf::Vector2f i_normal, Impact i_kind);

    void Update(float i_dT);

    // World-space draw into the scene: decals and blood, then glowing effects.
    void Render(sf::RenderTarget &i_target);

    // The glowing effects again, additively into the light map, so they stay
    // bright in the dark instead of being multiplied away.
    void RenderEmissive(sf::RenderTarget &i_lightmap);

    // Lights cast by live muzzle flashes and hot impacts.
    void CollectLights(std::vector<Light> &o_lights) const;

    std::size_t TracerCount() const { return m_tracers.size(); }
    std::size_t SparkCount() const { return m_sparks.size(); }
    std::size_t DecalCount() const { return m_decals.size(); }
    std::size_t FlashCount() const { return m_flashes.size(); }

    static constexpr std::size_t MaxTracers = 64;
    static constexpr std::size_t MaxSparks = 600;
    static constexpr std::size_t MaxDecals = 96;
    static constexpr std::size_t MaxSmoke = 160;

private:
    struct Tracer { sf::Vector2f m_start, m_end; sf::Color m_color; float m_age = 0.f; };
    struct Flash { sf::Vector2f m_position; float m_angle, m_strength, m_age = 0.f; };
    struct Spark { sf::Vector2f m_position, m_velocity; sf::Color m_color; float m_age = 0.f, m_life, m_size; bool m_glows; };
    struct Decal { sf::Vector2f m_position; sf::Color m_color; float m_age = 0.f, m_life, m_size; };
    struct Smoke { sf::Vector2f m_position, m_velocity; float m_age = 0.f, m_life, m_startSize, m_endSize; };
    struct Blast { sf::Vector2f m_position; float m_radius, m_age = 0.f; };
    static constexpr float BlastLife = 0.35f;
    std::vector<Smoke> m_smoke;
    std::vector<Blast> m_blasts;
    std::vector<Light> m_frameLights;

    void BuildGlow(sf::VertexArray &o_vertices) const;

    float Random(float i_min, float i_max);

    static constexpr float TracerLife = 0.09f;
    static constexpr float FlashLife = 0.06f;

    std::vector<Tracer> m_tracers;
    std::vector<Flash> m_flashes;
    std::vector<Spark> m_sparks;
    std::vector<Decal> m_decals;
    std::mt19937 m_rng;
    sf::VertexArray m_glow{sf::Triangles};
    sf::VertexArray m_solid{sf::Triangles};
};
