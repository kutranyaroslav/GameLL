#include <gtest/gtest.h>

#include <cmath>

#include "EventManager.h"
#include "Gamepad.h"

TEST(Gamepad, InsideTheDeadZoneIsZero) {
    EXPECT_EQ(Gamepad::ApplyDeadZone({0.1f, -0.15f}, 0.25f), sf::Vector2f(0.f, 0.f));
    EXPECT_EQ(Gamepad::ApplyDeadZone({0.f, 0.f}, 0.25f), sf::Vector2f(0.f, 0.f));
}

TEST(Gamepad, FullTiltIsFullSpeed) {
    const sf::Vector2f right = Gamepad::ApplyDeadZone({1.f, 0.f}, 0.25f);
    EXPECT_FLOAT_EQ(right.x, 1.f);
    EXPECT_FLOAT_EQ(right.y, 0.f);
}

TEST(Gamepad, OutputStartsFromZeroAtTheDeadZoneEdge) {
    const sf::Vector2f justOut = Gamepad::ApplyDeadZone({0.26f, 0.f}, 0.25f);
    EXPECT_GT(justOut.x, 0.f);
    EXPECT_LT(justOut.x, 0.05f);
    const sf::Vector2f half = Gamepad::ApplyDeadZone({0.625f, 0.f}, 0.25f);
    EXPECT_NEAR(half.x, 0.5f, 1e-5f);
}

TEST(Gamepad, KeepsTheDirection) {
    const sf::Vector2f diagonal = Gamepad::ApplyDeadZone({0.7f, 0.7f}, 0.25f);
    EXPECT_NEAR(diagonal.x, diagonal.y, 1e-6f);
    EXPECT_LE(std::hypot(diagonal.x, diagonal.y), 1.f + 1e-5f);
}

TEST(Gamepad, OutOfRangeInputIsClamped) {
    const sf::Vector2f out = Gamepad::ApplyDeadZone({3.f, 0.f}, 0.25f);
    EXPECT_FLOAT_EQ(out.x, 1.f);
}

namespace {
    struct Recorder {
        int calls = 0;

        void On(EventDetails *) { ++calls; }
    };
}

// A joystick button binding fires only for its own button.
TEST(Gamepad, ButtonBindingsMatchTheirButton) {
    EventManager events;
    auto *binding = new Binding("Test_PadX");
    binding->BindEvent(EventType::JButtonDown, EventInfo(2));
    ASSERT_TRUE(events.AddBinding(binding));
    Recorder recorder;
    events.AddCallback(StateType(0), "Test_PadX", &Recorder::On, &recorder);

    sf::Event other;
    other.type = sf::Event::JoystickButtonPressed;
    other.joystickButton.joystickId = 0;
    other.joystickButton.button = 0;
    events.HandleEvent(other);
    events.Update();
    EXPECT_EQ(recorder.calls, 0);

    sf::Event pressX = other;
    pressX.joystickButton.button = 2;
    events.HandleEvent(pressX);
    events.Update();
    EXPECT_EQ(recorder.calls, 1);
}
