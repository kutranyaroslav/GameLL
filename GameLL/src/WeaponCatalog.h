#pragma once
#include <SFML/Graphics/Color.hpp>
#include <istream>
#include <string>
#include <unordered_map>
#include <vector>

// How a firearm behaves. One line per weapon in nav/Weapons.cfg, keyed by the
// weapon's item id in Items.cfg; see that file for what each field does.
struct WeaponDef {
    std::string m_item;              // Items.cfg string id
    std::string m_name = "Weapon";   // shown on the HUD
    bool m_automatic = false;        // keeps firing while the trigger is held
    int m_damage = 20;               // per pellet, at full strength
    float m_range = 700.f;           // world units
    float m_falloffStart = 1.f;      // fraction of range after which damage drops to m_falloffMin
    float m_falloffMin = 1.f;        // damage multiplier at full range
    float m_interval = 0.3f;         // seconds between shots
    int m_pellets = 1;               // projectiles per shot
    float m_spread = 2.f;            // cone width in degrees while standing still
    float m_moveSpreadMultiplier = 1.8f; // cone multiplier while moving
    int m_magazine = 12;             // rounds per magazine
    float m_reloadTime = 1.3f;       // seconds
    std::string m_ammo;              // Items.cfg id of the ammunition; empty = unlimited reserve
    sf::Color m_tracer = sf::Color(255, 214, 150);
    float m_recoil = 0.15f;          // screen trauma per shot (0..1)
    float m_flash = 1.f;             // muzzle flash light strength
    std::string m_fireSound;         // .sound names in Assets/SoundsFiles
    std::string m_reloadSound;
    std::string m_dryFireSound;

    // Thrown weapons (fire=throw): thrown from the inventory, one item per throw.
    bool m_thrown = false;
    float m_fuse = 2.2f;             // seconds from the throw to the blast
    float m_blastRadius = 110.f;     // world units; damage falls to nothing at the edge
    float m_throwRange = 260.f;      // furthest landing point
    std::string m_bounceSound;

    // Damage of one pellet that travelled i_distance.
    int DamageAt(float i_distance) const;
};

class WeaponCatalog {
public:
    // Reads nav/<file>. Returns false if the file cannot be opened.
    bool Load(const std::string &i_file = "Weapons.cfg");

    // Parses the file format from any stream; returns the number of weapons read.
    // Bad fields are reported to std::cerr and keep their defaults.
    std::size_t LoadFrom(std::istream &i_stream);

    const WeaponDef *Find(const std::string &i_item) const;

    std::size_t Size() const { return m_weapons.size(); }

    // Firearms (not thrown) in the order of the file: number key 1 selects the first.
    std::vector<const WeaponDef *> Firearms() const;

private:
    std::unordered_map<std::string, WeaponDef> m_weapons;
    std::vector<std::string> m_order;
};
