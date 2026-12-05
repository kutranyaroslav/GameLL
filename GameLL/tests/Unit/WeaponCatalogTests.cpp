#include <gtest/gtest.h>

#include <sstream>

#include "WeaponCatalog.h"

TEST(WeaponCatalog, ParsesEveryField) {
    std::istringstream file(
        "|comment line\n"
        "Shotgun name=Pump_Shotgun fire=single damage=13 range=380 falloff_start=0.3 falloff_min=0.25 "
        "interval=0.85 pellets=7 spread=16 move_spread=1.4 magazine=6 reload=2.4 ammo=Shells "
        "tracer=255,190,120 recoil=0.45 flash=1.6 sound=Bang reload_sound=Clack dry_sound=Click\r\n");
    WeaponCatalog catalog;
    ASSERT_EQ(catalog.LoadFrom(file), 1u);
    const WeaponDef *def = catalog.Find("Shotgun");
    ASSERT_NE(def, nullptr);
    EXPECT_EQ(def->m_name, "Pump Shotgun");
    EXPECT_FALSE(def->m_automatic);
    EXPECT_EQ(def->m_damage, 13);
    EXPECT_FLOAT_EQ(def->m_range, 380.f);
    EXPECT_EQ(def->m_pellets, 7);
    EXPECT_FLOAT_EQ(def->m_spread, 16.f);
    EXPECT_EQ(def->m_magazine, 6);
    EXPECT_FLOAT_EQ(def->m_reloadTime, 2.4f);
    EXPECT_EQ(def->m_ammo, "Shells");
    EXPECT_EQ(def->m_tracer, sf::Color(255, 190, 120));
    EXPECT_EQ(def->m_fireSound, "Bang");
    EXPECT_EQ(def->m_reloadSound, "Clack");
    EXPECT_EQ(def->m_dryFireSound, "Click");
}

TEST(WeaponCatalog, AmmoNoneMeansUnlimited) {
    std::istringstream file("Pistol ammo=none fire=auto\n");
    WeaponCatalog catalog;
    catalog.LoadFrom(file);
    ASSERT_NE(catalog.Find("Pistol"), nullptr);
    EXPECT_TRUE(catalog.Find("Pistol")->m_ammo.empty());
    EXPECT_TRUE(catalog.Find("Pistol")->m_automatic);
    EXPECT_EQ(catalog.Find("Nothing"), nullptr);
}

TEST(WeaponCatalog, BadValuesKeepDefaultsAndLimitsApply) {
    std::istringstream file("Odd damage=lots pellets=500 magazine=0 interval=0 tracer=red falloff_min=7\n");
    WeaponCatalog catalog;
    catalog.LoadFrom(file);
    const WeaponDef *def = catalog.Find("Odd");
    ASSERT_NE(def, nullptr);
    EXPECT_EQ(def->m_damage, WeaponDef().m_damage);
    EXPECT_EQ(def->m_pellets, 32);
    EXPECT_EQ(def->m_magazine, 1);
    EXPECT_GE(def->m_interval, 0.02f);
    EXPECT_EQ(def->m_tracer, WeaponDef().m_tracer);
    EXPECT_FLOAT_EQ(def->m_falloffMin, 1.f);
}

TEST(WeaponCatalog, DamageFallsOffWithDistance) {
    WeaponDef def;
    def.m_damage = 20;
    def.m_range = 400.f;
    def.m_falloffStart = 0.5f;
    def.m_falloffMin = 0.25f;
    EXPECT_EQ(def.DamageAt(0.f), 20);
    EXPECT_EQ(def.DamageAt(200.f), 20);
    EXPECT_EQ(def.DamageAt(300.f), 13);  // halfway through the falloff: 0.625 x 20 = 12.5
    EXPECT_EQ(def.DamageAt(400.f), 5);
    EXPECT_EQ(def.DamageAt(900.f), 5);
}

TEST(WeaponCatalog, GameConfigLoads) {
    WeaponCatalog catalog;
    ASSERT_TRUE(catalog.Load());
    for (const char *weapon: {"WeaponDefault", "Shotgun", "SMG"}) {
        EXPECT_NE(catalog.Find(weapon), nullptr) << weapon;
    }
    EXPECT_GT(catalog.Find("Shotgun")->m_pellets, 1);
    EXPECT_FALSE(catalog.Find("WeaponDefault")->m_name.empty());
    EXPECT_TRUE(catalog.Find("SMG")->m_automatic);
}
