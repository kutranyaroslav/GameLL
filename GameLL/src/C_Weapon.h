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
#define AIM_WIDTH 30
#define ATTACK_MELEE_RANGE 100;
#define ATTACK_GUN_RANGE 1000;
#define ATTACK_CROUCH_RANGE 1000;
struct PendingAttack {
    EntityId target;
    int damage;
    Direction AttackDirection;
};
class C_Weapon: public C_Base{
    public:
    C_Weapon(): C_Base(Component::Weapon) {
        m_Aim.setSize(sf::Vector2f(AIM_WIDTH, AIM_WIDTH));
        m_Aim.setFillColor(sf::Color::Transparent);
        m_Aim.setOutlineColor(sf::Color::Red);
        m_Aim.setOutlineThickness(2);
    }
    void ReadIn(std::stringstream& i_stream) override;
    void SetWeaponEquiped(const bool& i_equiped);
    bool GetWeaponEquiped();
    bool SetWeaponSelected(const Items::ItemId& i_item);
    std::vector<std::string>* GetStateAnimations(const EntityState& i_attack);
    Items::ItemId& GetSelectedItem();
    Direction GetAttackDir(const sf::Vector2f& i_attackerPos, const sf::Vector2f& i_receiverPos2,
        const Direction& i_playeDir);
    bool TargetReachable(const EntityState& i_state, const sf::Vector2f& i_senderPos,
        const sf::Vector2f& i_targetPos, const Direction& i_playerDir);
    void AddPendingAttack(const PendingAttack& i_pendingAttack);
    std::optional<PendingAttack> TakePendingAttack();
    sf::RectangleShape* GetAim();
private:
    std::unordered_map<EntityState, std::vector<std::string>> m_attacks;
    std::optional<PendingAttack> m_pendingAttack;
    Items::ItemId m_weaponSelected = Items::INVALID_ITEM_ID;
    bool m_weaponEquiped = false;
    sf::RectangleShape m_Aim;
};


#endif //GAMELL_C_WEAPON_H
