//
// Created by mariakutran on 28.11.2026.
//

#ifndef GAMELL_C_WEAPON_H
#define GAMELL_C_WEAPON_H
#include "C_Base.h"
#include "C_State.h"
#include <SFML/Graphics.hpp>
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
    Direction AttackDirection;
    sf::Vector2f hitPoint;
};

class C_Weapon : public C_Base {
public:
    C_Weapon() : C_Base(Component::Weapon) {
        m_Aim.setSize(sf::Vector2f(initial_AIM, initial_AIM));
        m_Aim.setFillColor(sf::Color::Transparent);
        m_Aim.setOutlineColor(sf::Color::Red);
        m_Aim.setOutlineThickness(2);
    }

    void ReadIn(std::stringstream &i_stream) override;

    void SetWeaponEquiped(const bool &i_equiped);

    bool GetWeaponEquiped();

    bool SetWeaponSelected(const Items::ItemId &i_item);

    std::vector<std::string> *GetStateAnimations(const EntityState &i_attack);

    Items::ItemId &GetSelectedItem();

    Direction GetAttackDir(const sf::Vector2f &i_attackerPos, const sf::Vector2f &i_receiverPos2,
                           const Direction &i_playeDir);

    bool TargetReachable(const EntityState &i_state, const sf::Vector2f &i_senderPos,
                         const sf::Vector2f &i_targetPos, const Direction &i_playerDir);

    void AddPendingAttack(const PendingAttack &i_pendingAttack);

    std::optional<PendingAttack> TakePendingAttack();

    sf::RectangleShape *GetAim();

    void SetAim(const int &i_size);

    void SetAttackMeleeRange(const int &i_range);

    void SetAttackGunRange(const int &i_range);

    void SetAttackCrouchRange(const int &i_range);

    int &GetAimSize();

    int &GetAttackMeleeRange();

    int &GetAttackGunRange();

    int &GetAttackCrouchRange();

    const int &GetInitialAimSize() const;

    const int &GetInitialAttackMeleeRange() const;

    const int &GetInitialAttackGunRange() const;

    const int &GetInitialAttackCrouchRange() const;

    // ---- Firearm state (see WeaponCatalog for the per-weapon rules) ----

    // Rounds loaded in i_item's magazine; i_full when that weapon was never used.
    int GetRounds(Items::ItemId i_item, int i_full) const;

    void SetRounds(Items::ItemId i_item, int i_rounds);

    float m_cooldown = 0.f;       // seconds until the next shot is allowed
    float m_reloadLeft = 0.f;     // seconds of reload remaining; 0 when not reloading
    float m_reloadTotal = 0.f;
    bool m_triggerHeld = false;   // automatic weapons fire while true
    float m_throwCooldown = 0.f;  // seconds until the next grenade can be thrown

    // Where shots leave the gun, relative to the entity position, for an entity
    // aiming to the right; rotated with the aim. From the entity file:
    // "Component 14 <forward> <side> <height>" (world units, height upwards).
    sf::Vector2f MuzzleOffset(float i_aimAngle) const;

private:
    std::unordered_map<Items::ItemId, int> m_rounds;
    float m_muzzleForward = 16.f;
    float m_muzzleSide = 0.f;
    float m_muzzleHeight = 0.f;

    std::unordered_map<EntityState, std::vector<std::string> > m_attacks;
    std::optional<PendingAttack> m_pendingAttack;
    Items::ItemId m_weaponSelected = Items::INVALID_ITEM_ID;
    bool m_weaponEquiped = false;
    sf::RectangleShape m_Aim;
    //initial data for the case if the data will be
    //changed we can comeback to the original one
    const int initial_AIM = 30;
    const int initial_ATTACK_MELEE_RANGE = 100;
    const int initial_ATTACK_GUN_RANGE = 1000;
    const int initial_ATTACK_CROUCH_RANGE = 1000;

    int AIM = 30;
    int ATTACK_MELEE_RANGE = 100;
    int ATTACK_GUN_RANGE = 1000;
    int ATTACK_CROUCH_RANGE = 1000;
};


#endif //GAMELL_C_WEAPON_H
