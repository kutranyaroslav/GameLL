#include <gtest/gtest.h>

#include "CombatEffects.h"

TEST(CombatEffects, ShotsLeaveATracerAndAFlashThatExpire) {
    CombatEffects effects;
    effects.AddShot({0, 0}, {100, 0}, sf::Color::Yellow, 1.f);
    EXPECT_EQ(effects.TracerCount(), 1u);
    EXPECT_EQ(effects.FlashCount(), 1u);
    std::vector<CombatEffects::Light> lights;
    effects.CollectLights(lights);
    ASSERT_EQ(lights.size(), 1u);
    EXPECT_GT(lights[0].m_radius, 0.f);
    effects.Update(0.5f);
    EXPECT_EQ(effects.TracerCount(), 0u);
    EXPECT_EQ(effects.FlashCount(), 0u);
}

TEST(CombatEffects, NoFlashWhenStrengthIsZero) {
    CombatEffects effects;
    effects.AddShot({0, 0}, {100, 0}, sf::Color::Yellow, 0.f);
    EXPECT_EQ(effects.FlashCount(), 0u);
}

TEST(CombatEffects, ImpactsSpawnDebrisAndADecal) {
    CombatEffects effects;
    effects.AddImpact({50, 0}, {-1, 0}, CombatEffects::Impact::Wall);
    EXPECT_GT(effects.SparkCount(), 0u);
    EXPECT_EQ(effects.DecalCount(), 1u);
    effects.AddImpact({50, 0}, {0, 0}, CombatEffects::Impact::Flesh);
    EXPECT_EQ(effects.DecalCount(), 2u);
    effects.AddImpact({50, 0}, {0, 0}, CombatEffects::Impact::None);
    EXPECT_EQ(effects.DecalCount(), 2u);
    effects.Update(1.f);
    EXPECT_EQ(effects.SparkCount(), 0u);
    EXPECT_EQ(effects.DecalCount(), 2u); // bullet holes and blood stay for a while
    effects.Update(30.f);
    EXPECT_EQ(effects.DecalCount(), 0u);
}

TEST(CombatEffects, PoolsAreCapped) {
    CombatEffects effects;
    for (int i = 0; i < 500; ++i) {
        effects.AddShot({0, 0}, {10, 0}, sf::Color::White, 1.f);
        effects.AddImpact({10, 0}, {-1, 0}, CombatEffects::Impact::Wall);
    }
    EXPECT_LE(effects.TracerCount(), CombatEffects::MaxTracers);
    EXPECT_LE(effects.SparkCount(), CombatEffects::MaxSparks);
    EXPECT_LE(effects.DecalCount(), CombatEffects::MaxDecals);
}

TEST(CombatEffects, ExplosionsFlashSmokeAndScorch) {
    CombatEffects effects;
    effects.AddExplosion({0, 0}, 100.f);
    EXPECT_EQ(effects.BlastCount(), 1u);
    EXPECT_GT(effects.SmokeCount(), 0u);
    EXPECT_GT(effects.SparkCount(), 0u);
    EXPECT_EQ(effects.DecalCount(), 1u);
    std::vector<CombatEffects::Light> lights;
    effects.CollectLights(lights);
    ASSERT_EQ(lights.size(), 1u);
    EXPECT_GT(lights[0].m_radius, 100.f);
    effects.Update(1.f);
    EXPECT_EQ(effects.BlastCount(), 0u);
    EXPECT_GT(effects.SmokeCount(), 0u); // smoke lingers
    effects.Update(3.f);
    EXPECT_EQ(effects.SmokeCount(), 0u);
}

TEST(CombatEffects, FrameLightsLastOneUpdate) {
    CombatEffects effects;
    effects.AddLight({5, 5}, 20.f, sf::Color::Red);
    std::vector<CombatEffects::Light> lights;
    effects.CollectLights(lights);
    EXPECT_EQ(lights.size(), 1u);
    effects.Update(0.016f);
    lights.clear();
    effects.CollectLights(lights);
    EXPECT_TRUE(lights.empty());
}
