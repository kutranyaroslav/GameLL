#pragma once
#include "CombatEffects.h"
#include "S_Base.h"
#include "Window.h"
#include "lighting/Lighting.h"
class Map;

// Builds the light map that the composite pass multiplies the scene by.
//
// The map starts at the ambient colour, so anywhere no light reaches keeps that
// fraction of its original brightness, and every light adds on top of it.
class S_Lighting : public S_Base {
public:
    S_Lighting(SystemManager *i_systemMgr);

    ~S_Lighting();

    void Update(float i_dT) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

    // Lighting subscribes to nothing, but Observer::Notify is pure virtual.
    void Notify(const Message &i_message) override {
    }

    // Draws every light into the window's light map, in world space.
    void Render(Window *i_wind);

    void SetAmbient(const sf::Color &i_ambient) { m_ambient = i_ambient; }

    // The player's flashlight: a cone toward the aim (or the facing direction).
    void SetFlashlight(bool i_on) { m_flashlightOn = i_on; }
    bool IsFlashlightOn() const { return m_flashlightOn; }

    // Occlusion is independent of gameplay solidity and painter order.
    void SetShadows(bool i_on) { m_shadows = i_on; }
    const sf::Color &GetAmbient() const { return m_ambient; }
    const sf::Color &GetIntitialAmbient() const { return m_initialAmbient; }

    // Refresh the dynamic part for editor previews or a render without a window.
    void CollectOccluders(Lighting::Field &field);
    void DrawDebug(sf::RenderTarget &target, Map &map);
    const Lighting::Stats &Counters() const { return m_pipeline.Counters(); }

private:
    void CollectLights();
    void DrawFlashlight(float dt);

    bool m_flashlightOn = true, m_shadows = true, m_initialized = false;
    float m_flashlightAngle = 0.f;
    sf::Clock m_frameClock;
    sf::Color m_ambient{46,52,54};
    sf::Color m_initialAmbient{46,52,54};
    Lighting::Field m_empty;
    Lighting::Pipeline m_pipeline;
    Lighting::Renderer m_renderer;
    std::vector<Lighting::Light> m_lights;
    std::vector<Lighting::Shape> m_dynamic;
    std::vector<CombatEffects::Light> m_transient;
};
