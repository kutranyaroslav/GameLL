//
// Created by mariakutran on 27.11.2026.
//

#ifndef GAMELL_S_HP_H
#define GAMELL_S_HP_H
#include "ECS_Types.h"
#include "SystemManager.h"
#include "S_Base.h"

class S_HP : public S_Base {
public:
    S_HP(SystemManager *i_systemManager);

    void Update(float i_dT) override;

    void Notify(const Message &i_message) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

    void SetPlayer(const EntityId &i_player);

    void ApplyLighting();

    // Camera shake and a red flash when the player is hurt.
    void PlayerHitFeedback(int i_damage);

private:
    void HandleDamage(const int &i_damage, const EntityId &i_target);

    void HandleHeal(const int &i_hp, const EntityId &i_target);
    void SetDead(const int& i_receiver);

    EntityId m_player = InvalidEntityId;
};


#endif //GAMELL_S_HP_H
