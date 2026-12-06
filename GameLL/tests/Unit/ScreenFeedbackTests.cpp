#include <gtest/gtest.h>

#include <cmath>

#include "ScreenFeedback.h"

TEST(ScreenFeedback, StartsQuiet) {
    ScreenFeedback feedback;
    EXPECT_EQ(feedback.GetShakeOffset(), sf::Vector2f(0.f, 0.f));
    EXPECT_EQ(feedback.GetFlashColor().a, 0);
}

TEST(ScreenFeedback, TraumaIsCappedAndDecays) {
    ScreenFeedback feedback;
    feedback.AddTrauma(0.7f);
    feedback.AddTrauma(0.7f);
    EXPECT_FLOAT_EQ(feedback.GetTrauma(), 1.f);
    feedback.Update(0.25f);
    EXPECT_NEAR(feedback.GetTrauma(), 1.f - ScreenFeedback::TraumaDecayPerSecond * 0.25f, 1e-5f);
    feedback.Update(10.f);
    EXPECT_FLOAT_EQ(feedback.GetTrauma(), 0.f);
    EXPECT_EQ(feedback.GetShakeOffset(), sf::Vector2f(0.f, 0.f));
}

TEST(ScreenFeedback, ShakeStaysWithinTheMaximumOffset) {
    ScreenFeedback feedback;
    feedback.AddTrauma(1.f);
    bool moved = false;
    for (int frame = 0; frame < 30; ++frame) {
        feedback.Update(0.001f); // keep trauma high while time advances
        feedback.AddTrauma(1.f);
        const sf::Vector2f offset = feedback.GetShakeOffset();
        EXPECT_LE(std::abs(offset.x), ScreenFeedback::MaxShakeOffset + 1e-4f);
        EXPECT_LE(std::abs(offset.y), ScreenFeedback::MaxShakeOffset + 1e-4f);
        if (offset != sf::Vector2f(0.f, 0.f)) { moved = true; }
    }
    EXPECT_TRUE(moved);
}

TEST(ScreenFeedback, SmallHitsShakeLessThanBigOnes) {
    ScreenFeedback small, big;
    small.AddTrauma(0.2f);
    big.AddTrauma(0.8f);
    small.Update(0.01f);
    big.Update(0.01f);
    const auto length = [](sf::Vector2f v) { return std::hypot(v.x, v.y); };
    EXPECT_LT(length(small.GetShakeOffset()), length(big.GetShakeOffset()));
}

TEST(ScreenFeedback, ShakeCanBeTurnedOff) {
    ScreenFeedback feedback;
    feedback.SetShakeEnabled(false);
    feedback.AddTrauma(1.f);
    feedback.Update(0.01f);
    EXPECT_EQ(feedback.GetShakeOffset(), sf::Vector2f(0.f, 0.f));
}

TEST(ScreenFeedback, FlashFadesOut) {
    ScreenFeedback feedback;
    feedback.Flash(sf::Color(150, 15, 15, 120), 0.4f);
    EXPECT_EQ(feedback.GetFlashColor().a, 120);
    EXPECT_EQ(feedback.GetFlashColor().r, 150);
    feedback.Update(0.2f);
    const sf::Uint8 half = feedback.GetFlashColor().a;
    EXPECT_GT(half, 0);
    EXPECT_LT(half, 120);
    feedback.Update(0.3f);
    EXPECT_EQ(feedback.GetFlashColor().a, 0);
}
