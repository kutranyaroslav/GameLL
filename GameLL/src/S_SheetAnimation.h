#pragma once
#include "S_Base.h"
#include "C_SpriteSheet.h"
#include "C_State.h"
#include <unordered_map>

class S_SheetAnimation : public S_Base {
public:
    S_SheetAnimation(SystemManager *i_systemMgr);

    void Update(float i_dT) override;

    void Notify(const Message &i_message) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

private:
    bool ChangeAnimation(const EntityId &i_entity, const std::string &i_anim, bool i_play, bool i_loop);

    std::unordered_map<EntityId, bool> m_doorAnimationToFinish;
};
