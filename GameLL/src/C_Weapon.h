//
// Created by mariakutran on 28.11.2026.
//

#ifndef GAMELL_C_WEAPON_H
#define GAMELL_C_WEAPON_H
#include "C_Base.h"
#include "C_State.h"
#include "SFML\Graphics.hpp"
#include "EntityManagerNew.h"
#include "Items.h"
#include "Directions.h"
#include <unordered_map>
#include <optional>
#include <vector>
#include <string>

struct PendingAttack {
    EntityId target;
    int damage;
};
class C_Weapon: public C_Base{
    public:
    C_Weapon(): C_Base(Component::Weapon){}
    void ReadIn(std::stringstream& i_stream) override;
    void SetWeaponEquiped(const bool& i_equiped);
    bool GetWeaponEquiped();
    bool SetWeaponSelected(const Items::ItemId& i_item);
    std::vector<std::string>* GetStateAnimations(const EntityState& i_attack);
    Items::ItemId& GetSelectedItem();
    Direction& GetAttackDir(const sf::Vector2f& i_entityPos1, const sf::Vector2f& i_entityPos2,
        const Direction& i_playeDir);
    void AddPendingAttack(const PendingAttack& i_pendingAttack);
    std::optional<PendingAttack> TakePendingAttack();
private:
    std::unordered_map<EntityState, std::vector<std::string>> m_attacks;
    std::optional<PendingAttack> m_pendingAttack;
    Items::ItemId m_weaponSelected = Items::INVALID_ITEM_ID;
    bool m_weaponEquiped = false;
};


#endif //GAMELL_C_WEAPON_H
