#include <gtest/gtest.h>

#include <cmath>
#include <set>
#include <utility>

#include "Ballistics.h"

namespace {
    // Full solid tiles at the listed cells, Tile_Size 32.
    Ballistics::SolidTileQuery Walls(std::set<std::pair<int, int>> i_cells, sf::FloatRect i_bounds = {0, 0, 32, 32}) {
        return [cells = std::move(i_cells), i_bounds](int x, int y, sf::FloatRect &o_bounds) {
            if (!cells.count({x, y})) { return false; }
            o_bounds = i_bounds;
            return true;
        };
    }
}

TEST(Ballistics, RectHitReportsPointAndNormal) {
    const auto hit = Ballistics::SegmentVersusRect({0, 16}, {100, 16}, {50, 0, 20, 32});
    ASSERT_TRUE(hit.m_hit);
    EXPECT_FLOAT_EQ(hit.m_point.x, 50.f);
    EXPECT_FLOAT_EQ(hit.m_point.y, 16.f);
    EXPECT_EQ(hit.m_normal, sf::Vector2f(-1.f, 0.f));
    EXPECT_FLOAT_EQ(hit.m_fraction, 0.5f);
}

TEST(Ballistics, RectMissAndShortSegment) {
    EXPECT_FALSE(Ballistics::SegmentVersusRect({0, 100}, {100, 100}, {50, 0, 20, 32}).m_hit);
    EXPECT_FALSE(Ballistics::SegmentVersusRect({0, 16}, {40, 16}, {50, 0, 20, 32}).m_hit);
}

TEST(Ballistics, StartingInsideARectHitsAtTheStart) {
    const auto hit = Ballistics::SegmentVersusRect({55, 10}, {200, 10}, {50, 0, 20, 32});
    ASSERT_TRUE(hit.m_hit);
    EXPECT_FLOAT_EQ(hit.m_fraction, 0.f);
}

TEST(Ballistics, WallStopsAHorizontalShot) {
    const auto hit = Ballistics::TraceTiles({16, 16}, {300, 16}, 32.f, Walls({{5, 0}}));
    ASSERT_TRUE(hit.m_hit);
    EXPECT_FLOAT_EQ(hit.m_point.x, 160.f);
    EXPECT_EQ(hit.m_normal, sf::Vector2f(-1.f, 0.f));
}

TEST(Ballistics, NearestWallWins) {
    const auto hit = Ballistics::TraceTiles({16, 16}, {300, 16}, 32.f, Walls({{8, 0}, {3, 0}}));
    ASSERT_TRUE(hit.m_hit);
    EXPECT_FLOAT_EQ(hit.m_point.x, 96.f);
}

TEST(Ballistics, ShootingLeftAndUpHitsTheFarFace) {
    const auto left = Ballistics::TraceTiles({300, 16}, {0, 16}, 32.f, Walls({{2, 0}}));
    ASSERT_TRUE(left.m_hit);
    EXPECT_FLOAT_EQ(left.m_point.x, 96.f);
    EXPECT_EQ(left.m_normal, sf::Vector2f(1.f, 0.f));
    const auto up = Ballistics::TraceTiles({16, 300}, {16, 0}, 32.f, Walls({{0, 1}}));
    ASSERT_TRUE(up.m_hit);
    EXPECT_FLOAT_EQ(up.m_point.y, 64.f);
}

TEST(Ballistics, DiagonalShotFindsTheWallItCrosses) {
    const auto hit = Ballistics::TraceTiles({0.5f, 0.5f}, {320.5f, 320.5f}, 32.f, Walls({{4, 4}}));
    ASSERT_TRUE(hit.m_hit);
    EXPECT_NEAR(hit.m_point.x, 128.f, 1e-3f);
    EXPECT_NEAR(hit.m_point.y, 128.f, 1e-3f);
}

TEST(Ballistics, ShotPastAWallDoesNotHitIt) {
    EXPECT_FALSE(Ballistics::TraceTiles({16, 16}, {300, 16}, 32.f, Walls({{5, 3}})).m_hit);
    EXPECT_FALSE(Ballistics::TraceTiles({16, 16}, {100, 16}, 32.f, Walls({{5, 0}})).m_hit);
}

// A tile whose solid part is a thin strip only stops shots through that strip.
TEST(Ballistics, PartialTilesOnlyBlockTheirSolidPart) {
    const auto strip = Walls({{2, 0}}, {0, 0, 32, 8});
    EXPECT_TRUE(Ballistics::TraceTiles({0, 4}, {200, 4}, 32.f, strip).m_hit);
    EXPECT_FALSE(Ballistics::TraceTiles({0, 20}, {200, 20}, 32.f, strip).m_hit);
}

TEST(Ballistics, NegativeCoordinatesAreWalkedToo) {
    const auto hit = Ballistics::TraceTiles({16, 16}, {-200, 16}, 32.f, Walls({{-3, 0}}));
    ASSERT_TRUE(hit.m_hit);
    EXPECT_FLOAT_EQ(hit.m_point.x, -64.f);
}

namespace {
    float Distance(sf::Vector2f a, sf::Vector2f b) { return std::hypot(a.x - b.x, a.y - b.y); }
}

TEST(LightOutline, OpenSpaceIsACircle) {
    const auto outline = Ballistics::LightOutline({100, 100}, 50.f, 32.f, Walls({}), 64);
    ASSERT_EQ(outline.size(), 64u);
    for (const auto &point: outline) { EXPECT_NEAR(Distance(point, {100, 100}), 50.f, 1e-3f); }
}

TEST(LightOutline, AWallCastsAShadow) {
    // Light at (16, 16); a wall column at tile x = 3 (96..128) from y = -1..1.
    const auto outline = Ballistics::LightOutline({16, 16}, 200.f, 32.f, Walls({{3, -1}, {3, 0}, {3, 1}}), 128, 0.f,
                                                  6.2831853f, 0.f);
    bool blockedRight = false, openLeft = false;
    for (const auto &point: outline) {
        const sf::Vector2f to = point - sf::Vector2f(16, 16);
        if (std::abs(to.y) < 4.f && to.x > 0.f) {
            blockedRight = true;
            EXPECT_NEAR(point.x, 96.f, 0.5f); // stops at the wall face
        }
        if (std::abs(to.y) < 4.f && to.x < 0.f) {
            openLeft = true;
            EXPECT_NEAR(Distance(point, {16, 16}), 200.f, 1e-2f);
        }
    }
    EXPECT_TRUE(blockedRight);
    EXPECT_TRUE(openLeft);
}

TEST(LightOutline, PenetrationLightsTheWallFace) {
    const auto outline = Ballistics::LightOutline({16, 16}, 200.f, 32.f, Walls({{3, 0}}), 360, 0.f, 6.2831853f, 6.f);
    for (const auto &point: outline) {
        const sf::Vector2f to = point - sf::Vector2f(16, 16);
        if (std::abs(to.y) < 1.f && to.x > 0.f) { EXPECT_NEAR(point.x, 102.f, 0.5f); }
    }
}

TEST(LightOutline, CornersGetExtraRaysForSharpShadows) {
    const auto plain = Ballistics::LightOutline({16, 16}, 200.f, 32.f, Walls({}), 64);
    const auto walled = Ballistics::LightOutline({16, 16}, 200.f, 32.f, Walls({{3, 0}}), 64);
    EXPECT_GT(walled.size(), plain.size());
}

TEST(LightOutline, ConesStayInsideTheirArc) {
    const float direction = 1.5707963f, arc = 0.8f; // pointing down, about 46 degrees wide
    const auto cone = Ballistics::LightOutline({0, 0}, 100.f, 32.f, Walls({{1, 2}}), 96, direction, arc);
    ASSERT_FALSE(cone.empty());
    for (const auto &point: cone) {
        const float angle = std::atan2(point.y, point.x);
        EXPECT_GE(angle, direction - arc / 2 - 1e-3f);
        EXPECT_LE(angle, direction + arc / 2 + 1e-3f);
    }
}
