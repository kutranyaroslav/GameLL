
#pragma once

#include "S_Base.h"
#include "Window.h"
#include "Directions.h"
#include "C_SpriteSheet.h"

#include <algorithm>
#include <cmath>
#include <vector>

#ifdef GAMELL_ENABLE_3D
#include "Model3D/Renderer.h"
#endif

class World;
class C_Position;

class S_Renderer : public S_Base {
public:
    S_Renderer(SystemManager *i_systemMgr);

    ~S_Renderer();

    void Update(float i_dT) override;

    void HandleEvent(
        const EntityId &i_entity,
        const EntityEvent &i_event
    ) override;

    void Notify(const Message &i_message) override;

    void RenderWorld(
        sf::RenderTarget &target,
        const sf::View &view,
        World *world
    );

    void Render(Window *window, unsigned int layer);

    void Render(
        sf::RenderTarget &target,
        const sf::View &view,
        unsigned int layer
    );

    void LoadMaterial(
        const std::string &i_materialName
    ) override;

    void LoadMaterials() override;

    void SortDrawables();

    void DebugMode();

    void ToggleHitBox();

    void ToggleHealthBar();

    bool &GetShowHitBox();

    bool &GetShowHealthBar();

    void SetContactShadows(bool i_on) {
        m_contactShadows = i_on;
    }

#ifdef GAMELL_ENABLE_3D
    const model3d::Renderer &ModelStats() const { return m_models; }
    unsigned visibleModels = 0;
    float modelRenderMs = 0.f;
    bool DrawModel(
        sf::RenderTarget &target,
        sf::Vector2f anchor,
        const model3d::Style &style,
        const std::vector<model3d::Draw> &parts
    );
#endif

private:
    struct Command {
        EntityId id;
        C_Position *position;
        SpriteSheet *sheet;
        bool parts;
        bool door;
        bool modelCandidate;
    };

    void Prepare(const sf::View &view);

    void DrawPrepared(
        sf::RenderTarget &target,
        unsigned layer
    );

    std::vector<std::vector<Command>> m_layers;
    std::vector<sf::Vertex> m_vertices;

#ifdef GAMELL_ENABLE_3D
    model3d::Renderer m_models;
#endif

    std::unordered_map<EntityId, std::string> m_lastAppearance;
    bool m_contactShadows = true;
    sf::VertexArray m_shadow;

    void DrawContactShadow(
        sf::RenderTarget &i_target,
        sf::Vector2f i_feet,
        float i_radiusX,
        bool packed = false
    );

    void SetSheetDirection(
        const EntityId &i_entity,
        const Direction &i_dir
    );

    // For dev mode
    bool m_showHitBox = false;
    bool m_showHealthBar = false;

    sf::RectangleShape m_AABB;
};
