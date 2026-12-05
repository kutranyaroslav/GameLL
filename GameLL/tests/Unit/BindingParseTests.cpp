#include <gtest/gtest.h>

#include <memory>

#include "EventManager.h"
#include "InputNames.h"

namespace {
    std::unique_ptr<Binding> Parse(const std::string &i_line, std::string &o_error) {
        return std::unique_ptr<Binding>(EventManager::ParseBinding(i_line, o_error));
    }
}

TEST(BindingParse, NumbersStillWork) {
    std::string error;
    auto binding = Parse("Key_R 5:17", error);
    ASSERT_TRUE(binding) << error;
    EXPECT_EQ(binding->m_name, "Key_R");
    ASSERT_EQ(binding->m_events.size(), 1u);
    EXPECT_EQ(binding->m_events[0].first, EventType::KeyDown);
    EXPECT_EQ(binding->m_events[0].second.m_code, sf::Keyboard::R);
}

TEST(BindingParse, NamesForEventsAndInputs) {
    std::string error;
    auto key = Parse("Reload KeyDown:R", error);
    ASSERT_TRUE(key) << error;
    EXPECT_EQ(key->m_events[0].second.m_code, sf::Keyboard::R);
    auto mouse = Parse("Aim MouseDown:Right\r", error);
    ASSERT_TRUE(mouse) << error;
    EXPECT_EQ(mouse->m_events[0].first, EventType::MButtonDown);
    EXPECT_EQ(mouse->m_events[0].second.m_code, sf::Mouse::Right);
    auto pad = Parse("PadReload PadDown:Y", error);
    ASSERT_TRUE(pad) << error;
    EXPECT_EQ(pad->m_events[0].first, EventType::JButtonDown);
    EXPECT_EQ(pad->m_events[0].second.m_code, 3);
    auto digit = Parse("Slot1 KeyDown:Num1", error);
    ASSERT_TRUE(digit) << error;
    EXPECT_EQ(digit->m_events[0].second.m_code, sf::Keyboard::Num1);
    auto ctrl = Parse("Crouch KeyDown:LCtrl", error);
    ASSERT_TRUE(ctrl) << error;
    EXPECT_EQ(ctrl->m_events[0].second.m_code, sf::Keyboard::LControl);
}

TEST(BindingParse, GuiEventsKeepInterfaceAndElement) {
    std::string error;
    auto binding = Parse("MainMenu_Play 27:MainMenu:Play", error);
    ASSERT_TRUE(binding) << error;
    EXPECT_EQ(binding->m_events[0].second.m_guiEvent.m_interface, "MainMenu");
    EXPECT_EQ(binding->m_events[0].second.m_guiEvent.m_element, "Play");
}

TEST(BindingParse, CommentsAndBlankLinesAreSkipped) {
    std::string error;
    EXPECT_FALSE(Parse("", error));
    EXPECT_TRUE(error.empty());
    EXPECT_FALSE(Parse("| a comment", error));
    EXPECT_TRUE(error.empty());
}

// The old parser threw std::invalid_argument on any of these and crashed the game.
TEST(BindingParse, MistakesAreReportedNotThrown) {
    std::string error;
    EXPECT_FALSE(Parse("Broken KeyDown", error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(Parse("Broken Typo:R", error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(Parse("Broken KeyDown:NoSuchKey", error));
    EXPECT_FALSE(error.empty());
    EXPECT_FALSE(Parse("Lonely", error));
    EXPECT_FALSE(error.empty());
}

TEST(InputNames, DisplayNamesAreReadable) {
    using InputNames::Device;
    EXPECT_EQ(InputNames::DisplayName(Device::Keyboard, sf::Keyboard::LControl), "Left Ctrl");
    EXPECT_EQ(InputNames::DisplayName(Device::Keyboard, sf::Keyboard::Num2), "2");
    EXPECT_EQ(InputNames::DisplayName(Device::Mouse, sf::Mouse::Right), "Right mouse");
    EXPECT_EQ(InputNames::DisplayName(Device::Pad, 7), "Pad Start");
    EXPECT_EQ(InputNames::CodeFromName(Device::Keyboard, "space"), sf::Keyboard::Space);
}
