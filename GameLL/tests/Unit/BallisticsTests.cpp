#include <gtest/gtest.h>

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
