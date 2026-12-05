#pragma once
#include "S_Base.h"
#include "Window.h"
#include "Directions.h"
#include "C_SpriteSheet.h"


class S_Renderer : public S_Base {
public:
    S_Renderer(SystemManager *i_systemMgr);

    ~S_Renderer();

    void Update(float i_dT) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void Notify(const Message &i_message) override;

    void Render(Window *window, unsigned int layer);

    void Render(sf::RenderTarget &target, const sf::View &view, unsigned int layer);

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

    void SortDrawables();

    void DebugMode();

    void ToggleHitBox();

    void ToggleHealthBar();

    bool &GetShowHitBox();

    bool &GetShowHealthBar();

private:
    void SetSheetDirection(const EntityId &i_entity, const Direction &i_dir);

    //For dev mode
    bool m_showHitBox = false;
    bool m_showHealthBar = false;
    sf::RectangleShape m_AABB;
};
