//
// Created by mariakutran on 29.11.2026.
//

#ifndef GAMELL_S_WEAPON_H
#define GAMELL_S_WEAPON_H
#include "S_Base.h"
class S_Weapon: public S_Base {
public:
    S_Weapon(SystemManager* i_systemManager);
    void Update(float i_dT) override;
    void Notify(const Message& i_message) override;
    void HandleEvent(const EntityId& i_entity, const EntityEvent& i_event)override;
    void LoadMaterial(const std::string& i_materialName) override;
    void LoadMaterials() override;
private:
    void HandleMeleeAttack(const EntityId& i_sender, const EntityId& i_receiver, const int& i_damage = 0);
    void HandleGunAttack(const EntityId&i_sender, const EntityId& i_receiver, const int& i_damage = 0);
    void HandleCrouchAttack(const EntityId& i_sender, const EntityId& i_receiver, const int& i_damage = 0);
};

#endif //GAMELL_S_WEAPON_H
