//
// Created by mariakutran on 29.11.2026.
//

#ifndef GAMELL_S_WEAPON_H
#define GAMELL_S_WEAPON_H
#include "S_Base.h"
#include "CombatEffects.h"
#include "WeaponCatalog.h"
#include "Throwables.h"
#include "Items.h"
#include <algorithm>
#include <random>
#include <string>

class C_Weapon;
class Window;

// Melee and firearms. Firearms follow nav/Weapons.cfg: fire rate, spread,
// pellets, magazine, reload and ammunition. Shots are traced against solid
// tiles, closed doors and NPCs, and leave tracers, flashes and impacts.
class S_Weapon : public S_Base {
public:
    S_Weapon(SystemManager *i_systemManager);

    void Update(float i_dT) override;

    void Notify(const Message &i_message) override;

    void HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) override;

    void LoadMaterial(const std::string &i_materialName) override;

    void LoadMaterials() override;

    //From here we get normalized vector of direction
    static sf::Vector2f GetAimDirection(const sf::Vector2f &i_entityPos,
                                        const sf::Vector2f &i_aimPos);

    static bool SegmentIntersectsRect(
        const sf::Vector2f &start,
        const sf::Vector2f &end,
        const sf::FloatRect &rect,
        sf::Vector2f &hitPoint);

    // ---- Firearm controls, called by the game state ----

    // Fires i_entity's selected firearm once if it is ready. Returns true if a
    // shot (or a dry click) happened.
    bool TryFire(const EntityId &i_entity);

    // Automatic weapons keep firing while the trigger is held.
    void SetTriggerHeld(const EntityId &i_entity, bool i_held);

    // Starts reloading if the magazine is not full and there is ammunition.
    bool StartReload(const EntityId &i_entity);

    // Selects the next (i_step 1) or previous (-1) firearm in the inventory.
    bool CycleWeapon(const EntityId &i_entity, int i_step);

    // Selects i_item if it is a firearm the entity carries.
    bool SelectWeapon(const EntityId &i_entity, Items::ItemId i_item);

    // Selects the i_slot-th firearm carried (0-based, in Items.cfg order).
    // Slot n is the n-th firearm of Weapons.cfg (1 pistol, 2 shotgun, 3 SMG). False if
    // the player does not carry it; o_name then gets its name, for a message.
    bool SelectWeaponSlot(const EntityId &i_entity, std::size_t i_slot, std::string *o_name = nullptr);

    // Firearms in the inventory, in Items.cfg order.
    std::vector<Items::ItemId> OwnedWeapons();

    // Throws a grenade (one Throwable item from the inventory) toward the reticle
    // while aiming, otherwise ahead. Returns true if one was thrown.
    bool ThrowGrenade(const EntityId &i_entity);

    // Throwable items the entity carries, and the first one's HUD name.
    int GrenadeCount(std::string *o_name = nullptr);

    std::size_t LiveGrenades() const { return m_grenades.size(); }

    struct HudInfo {
        bool m_valid = false;
        std::string m_name;
        int m_rounds = 0;
        int m_magazine = 0;
        int m_reserve = -1;          // -1: unlimited
        float m_reloadProgress = -1.f; // 0..1 while reloading, -1 otherwise
        float m_spread = 0.f;        // current aiming cone in degrees
    };

    HudInfo GetHudInfo(const EntityId &i_entity);

    // Draws decals, debris, tracers and flashes into the scene, in world space.
    void RenderEffects(Window *i_wind);

    CombatEffects &GetEffects() { return m_effects; }

    const WeaponCatalog &GetCatalog() const { return m_catalog; }
    // The firearm rules for the entity's selected item, or nullptr if it has none.
    const WeaponDef *SelectedWeapon(const EntityId &i_entity, C_Weapon *i_weapon, Items::ItemId *o_item = nullptr);


private:
    void HandleMeleeAttack(const EntityId &i_sender);

    void HandleGunAttack(const EntityId &i_sender);

    void HandleCrouchAttack(const EntityId &i_sender);


    // Ammunition left outside the magazine; -1 when unlimited.
    int Reserve(const WeaponDef &i_def);

    void FinishReload(const EntityId &i_entity, C_Weapon *i_weapon);

    // Damage, hurt animation and facing for a hit NPC.
    void ApplyHit(const EntityId &i_target, int i_damage, const sf::Vector2f &i_from);

    void PlaySound(const std::string &i_sound, const sf::Vector2f &i_position, unsigned int i_elevation);

    float CurrentSpread(const EntityId &i_entity, const WeaponDef &i_def);

    WeaponCatalog m_catalog;
    CombatEffects m_effects;
    std::mt19937 m_rng;
    WeaponDef m_fallback;  // for weapon items without a Weapons.cfg line

    struct LiveGrenade {
        Throwables::Projectile m_projectile;
        float m_fuse;
        unsigned int m_elevation;
        const WeaponDef *m_def;
    };

    // The Throwable item to throw next and its rules, or nullptr if none is carried.
    const WeaponDef *NextThrowable(Items::ItemId *o_item);

    void UpdateGrenades(float i_dT);

    void Explode(const LiveGrenade &i_grenade);

    void DrawGrenades(sf::RenderTarget &i_target);

    std::vector<LiveGrenade> m_grenades;
    sf::VertexArray m_grenadeShapes{sf::Triangles};
};

#endif //GAMELL_S_WEAPON_H
