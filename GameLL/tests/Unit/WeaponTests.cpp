#include <gtest/gtest.h>

#include "S_Weapon.h"

TEST(WeaponAim, PointsTowardTheTarget) {
    const sf::Vector2f dir = S_Weapon::GetAimDirection({10.f, 10.f}, {13.f, 14.f});
    EXPECT_FLOAT_EQ(dir.x, 0.6f);
    EXPECT_FLOAT_EQ(dir.y, 0.8f);
}

// Regression: aiming at the entity's own position divided by zero.
TEST(WeaponAim, ZeroLengthAimGivesZeroVector) {
    const sf::Vector2f dir = S_Weapon::GetAimDirection({5.f, 5.f}, {5.f, 5.f});
    EXPECT_EQ(dir.x, 0.f);
    EXPECT_EQ(dir.y, 0.f);
}

TEST(WeaponRay, HitsTheNearEdgeOfARect) {
    sf::Vector2f hit;
    const sf::FloatRect target(10.f, -5.f, 10.f, 10.f);
    ASSERT_TRUE(S_Weapon::SegmentIntersectsRect({0.f, 0.f}, {100.f, 0.f}, target, hit));
    EXPECT_FLOAT_EQ(hit.x, 10.f);
    EXPECT_FLOAT_EQ(hit.y, 0.f);
}

TEST(WeaponRay, MissesARectBesideThePath) {
    sf::Vector2f hit;
    const sf::FloatRect target(10.f, 20.f, 10.f, 10.f);
    EXPECT_FALSE(S_Weapon::SegmentIntersectsRect({0.f, 0.f}, {100.f, 0.f}, target, hit));
}

TEST(WeaponRay, StopsAtTheEndOfTheRange) {
    sf::Vector2f hit;
    const sf::FloatRect target(50.f, -5.f, 10.f, 10.f);
    EXPECT_FALSE(S_Weapon::SegmentIntersectsRect({0.f, 0.f}, {40.f, 0.f}, target, hit));
}

TEST(WeaponRay, IgnoresEmptyRects) {
    sf::Vector2f hit;
    EXPECT_FALSE(S_Weapon::SegmentIntersectsRect({0.f, 0.f}, {100.f, 0.f}, sf::FloatRect(10.f, 0.f, 0.f, 0.f), hit));
}
