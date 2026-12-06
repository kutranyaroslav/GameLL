#include <gtest/gtest.h>

#include <cmath>
#include <set>
#include <utility>

#include "Throwables.h"

namespace {
    Ballistics::SolidTileQuery Walls(std::set<std::pair<int, int>> i_cells) {
        return [cells = std::move(i_cells)](int x, int y, sf::FloatRect &o_bounds) {
            if (!cells.count({x, y})) { return false; }
            o_bounds = {0, 0, 32, 32};
            return true;
        };
    }

    // Steps until resting (or a time limit); returns the number of bounces.
    int Simulate(Throwables::Projectile &io_projectile, const Ballistics::SolidTileQuery &i_walls, float i_seconds = 6.f) {
        int bounces = 0;
        for (float t = 0.f; t < i_seconds && !io_projectile.m_resting; t += 1.f / 120.f) {
            if (Throwables::Step(io_projectile, 1.f / 120.f, 32.f, i_walls)) { ++bounces; }
        }
        return bounces;
    }
}

TEST(Throwables, FirstLandingIsAtTheTarget) {
    Throwables::Projectile grenade = Throwables::Launch({0, 0}, {200, 0}, 300.f);
    float landedAt = -1.f;
    for (float t = 0.f; t < 2.f; t += 1.f / 240.f) {
        Throwables::Step(grenade, 1.f / 240.f, 32.f, Walls({}));
        if (grenade.m_height == 0.f && landedAt < 0.f) { landedAt = grenade.m_position.x; }
        if (landedAt >= 0.f) { break; }
    }
    EXPECT_NEAR(landedAt, 200.f, 8.f);
}

TEST(Throwables, ArcsUpwardsOnTheWay) {
    Throwables::Projectile grenade = Throwables::Launch({0, 0}, {200, 0}, 300.f);
    float highest = 0.f;
    for (float t = 0.f; t < Throwables::FlightTime; t += 1.f / 240.f) {
        Throwables::Step(grenade, 1.f / 240.f, 32.f, Walls({}));
        highest = std::max(highest, grenade.m_height);
    }
    EXPECT_GT(highest, 20.f);
}

TEST(Throwables, RangeIsCapped) {
    const Throwables::Projectile grenade = Throwables::Launch({0, 0}, {1000, 0}, 250.f);
    EXPECT_NEAR(grenade.m_velocity.x * Throwables::FlightTime, 250.f, 0.01f);
}

TEST(Throwables, HopsThenRollsToAStop) {
    Throwables::Projectile grenade = Throwables::Launch({0, 0}, {150, 0}, 300.f);
    const int bounces = Simulate(grenade, Walls({}));
    EXPECT_TRUE(grenade.m_resting);
    EXPECT_GE(bounces, 1);
    EXPECT_GT(grenade.m_position.x, 150.f); // it keeps going a little after landing
    EXPECT_LT(grenade.m_position.x, 260.f);
}

TEST(Throwables, BouncesOffWallsAndStaysOnThisSide) {
    // Wall at tile x = 3 (96..128); thrown hard toward it from x = 16.
    Throwables::Projectile grenade = Throwables::Launch({16, 16}, {400, 16}, 400.f);
    Simulate(grenade, Walls({{3, -1}, {3, 0}, {3, 1}}));
    EXPECT_TRUE(grenade.m_resting);
    EXPECT_LT(grenade.m_position.x, 96.f);
}

TEST(Throwables, BlastDamageFallsOffAndEndsAtTheRadius) {
    EXPECT_EQ(Throwables::BlastDamage(90, 100.f, 0.f), 90);
    const int mid = Throwables::BlastDamage(90, 100.f, 50.f);
    EXPECT_GT(mid, 20);
    EXPECT_LT(mid, 45);
    EXPECT_GE(Throwables::BlastDamage(90, 100.f, 99.f), 1);
    EXPECT_EQ(Throwables::BlastDamage(90, 100.f, 100.f), 0);
    EXPECT_EQ(Throwables::BlastDamage(90, 100.f, 300.f), 0);
}
