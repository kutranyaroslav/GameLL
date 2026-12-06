#include "WeaponCatalog.h"
#include "Utilitites.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

int WeaponDef::DamageAt(float i_distance) const {
    if (m_range <= 0.f) { return m_damage; }
    const float travelled = std::clamp(i_distance / m_range, 0.f, 1.f);
    if (travelled <= m_falloffStart || m_falloffStart >= 1.f) { return m_damage; }
    const float t = (travelled - m_falloffStart) / (1.f - m_falloffStart);
    const float multiplier = 1.f + (m_falloffMin - 1.f) * t;
    return std::max(1, static_cast<int>(static_cast<float>(m_damage) * multiplier + 0.5f));
}

bool WeaponCatalog::Load(const std::string &i_file) {
    std::ifstream in(Utils::GetWorkingDirectory() + "nav/" + i_file);
    if (!in) {
        std::cerr << "! WeaponCatalog: can not open nav/" << i_file << '\n';
        return false;
    }
    LoadFrom(in);
    return true;
}

namespace {
    bool ParseColor(const std::string &i_text, sf::Color &o_color) {
        std::stringstream fields(i_text);
        int r, g, b;
        char comma1, comma2;
        if (!(fields >> r >> comma1 >> g >> comma2 >> b) || comma1 != ',' || comma2 != ',') { return false; }
        o_color = sf::Color(static_cast<sf::Uint8>(std::clamp(r, 0, 255)), static_cast<sf::Uint8>(std::clamp(g, 0, 255)),
                            static_cast<sf::Uint8>(std::clamp(b, 0, 255)));
        return true;
    }

    template<class T>
    bool ParseNumber(const std::string &i_text, T &o_value) {
        std::stringstream fields(i_text);
        T value;
        if (!(fields >> value) || !fields.eof()) { return false; }
        o_value = value;
        return true;
    }
}

std::size_t WeaponCatalog::LoadFrom(std::istream &i_stream) {
    std::size_t read = 0;
    std::string line;
    while (std::getline(i_stream, line)) {
        if (!line.empty() && line.back() == '\r') { line.pop_back(); }
        std::stringstream fields(line);
        WeaponDef def;
        if (!(fields >> def.m_item) || def.m_item[0] == '|' || def.m_item[0] == '#') { continue; }
        std::string field;
        while (fields >> field) {
            const auto equals = field.find('=');
            if (equals == std::string::npos) {
                std::cerr << "! Weapons.cfg: " << def.m_item << ": expected key=value, got " << field << '\n';
                continue;
            }
            const std::string key = field.substr(0, equals), value = field.substr(equals + 1);
            bool ok = true;
            if (key == "name") { def.m_name = value; std::replace(def.m_name.begin(), def.m_name.end(), '_', ' '); }
            else if (key == "fire") {
                def.m_automatic = value == "auto";
                def.m_thrown = value == "throw";
                ok = value == "auto" || value == "single" || value == "throw";
            }
            else if (key == "fuse") { ok = ParseNumber(value, def.m_fuse); }
            else if (key == "blast_radius") { ok = ParseNumber(value, def.m_blastRadius); }
            else if (key == "throw_range") { ok = ParseNumber(value, def.m_throwRange); }
            else if (key == "bounce_sound") { def.m_bounceSound = value; }
            else if (key == "damage") { ok = ParseNumber(value, def.m_damage); }
            else if (key == "range") { ok = ParseNumber(value, def.m_range); }
            else if (key == "falloff_start") { ok = ParseNumber(value, def.m_falloffStart); }
            else if (key == "falloff_min") { ok = ParseNumber(value, def.m_falloffMin); }
            else if (key == "interval") { ok = ParseNumber(value, def.m_interval); }
            else if (key == "pellets") { ok = ParseNumber(value, def.m_pellets); }
            else if (key == "spread") { ok = ParseNumber(value, def.m_spread); }
            else if (key == "move_spread") { ok = ParseNumber(value, def.m_moveSpreadMultiplier); }
            else if (key == "magazine") { ok = ParseNumber(value, def.m_magazine); }
            else if (key == "reload") { ok = ParseNumber(value, def.m_reloadTime); }
            else if (key == "ammo") { def.m_ammo = value == "none" ? "" : value; }
            else if (key == "tracer") { ok = ParseColor(value, def.m_tracer); }
            else if (key == "recoil") { ok = ParseNumber(value, def.m_recoil); }
            else if (key == "flash") { ok = ParseNumber(value, def.m_flash); }
            else if (key == "sound") { def.m_fireSound = value; }
            else if (key == "reload_sound") { def.m_reloadSound = value; }
            else if (key == "dry_sound") { def.m_dryFireSound = value; }
            else { std::cerr << "! Weapons.cfg: " << def.m_item << ": unknown key " << key << '\n'; }
            if (!ok) { std::cerr << "! Weapons.cfg: " << def.m_item << ": bad value " << field << '\n'; }
        }
        def.m_pellets = std::clamp(def.m_pellets, 1, 32);
        def.m_magazine = std::max(1, def.m_magazine);
        def.m_interval = std::max(0.02f, def.m_interval);
        def.m_falloffStart = std::clamp(def.m_falloffStart, 0.f, 1.f);
        def.m_falloffMin = std::clamp(def.m_falloffMin, 0.f, 1.f);
        if (!m_weapons.count(def.m_item)) { m_order.push_back(def.m_item); }
        m_weapons[def.m_item] = def;
        ++read;
    }
    return read;
}

const WeaponDef *WeaponCatalog::Find(const std::string &i_item) const {
    const auto found = m_weapons.find(i_item);
    return found == m_weapons.end() ? nullptr : &found->second;
}

std::vector<const WeaponDef *> WeaponCatalog::Firearms() const {
    std::vector<const WeaponDef *> firearms;
    for (const std::string &item: m_order) {
        const WeaponDef *def = Find(item);
        if (def && !def->m_thrown) { firearms.push_back(def); }
    }
    return firearms;
}
