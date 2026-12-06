#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>

#include "ControlsMenu.h"
#include "EventManager.h"
#include "Settings.h"
#include "StateManager.h"

namespace fs = std::filesystem;

// Points the user's settings folder (and so bindings.cfg) at a temporary folder.
class RebindingTest : public ::testing::Test {
protected:
    void SetUp() override {
        m_folder = fs::temp_directory_path() / ("gamell-bindings-" + std::to_string(std::rand()));
        fs::create_directories(m_folder);
#if defined(_WIN32)
        _putenv_s("APPDATA", m_folder.string().c_str());
#elif defined(__APPLE__)
        setenv("HOME", m_folder.string().c_str(), 1);
#else
        setenv("XDG_CONFIG_HOME", m_folder.string().c_str(), 1);
#endif
        Settings::Get().SetSavingEnabled(true);
    }

    void TearDown() override {
        std::error_code error;
        fs::remove_all(m_folder, error);
    }

    static sf::Event KeyPress(sf::Keyboard::Key i_key) {
        sf::Event event{};
        event.type = sf::Event::KeyPressed;
        event.key.code = i_key;
        return event;
    }

    static int FirstCode(const EventManager &i_events, const std::string &i_name) {
        const Binding *binding = i_events.FindBinding(i_name);
        return binding && !binding->m_events.empty() ? binding->m_events.front().second.m_code : -1;
    }

    fs::path m_folder;
};

TEST_F(RebindingTest, EveryActionUsesAnExistingBinding) {
    EventManager events;
    for (const std::string &name: ControlsMenu::BindingNames()) {
        EXPECT_NE(events.FindBinding(name), nullptr) << name << " is not in binding_config.cfg";
    }
}

TEST_F(RebindingTest, ChangedKeysAreSavedAndLoadedBack) {
    {
        EventManager events;
        SharedContext context;
        context.m_eventManager = &events;
        ControlsMenu menu(&context);
        menu.Open();
        for (int i = 0; i < 8; ++i) { menu.OnKey("Key_Down"); }        // Reload
        ASSERT_EQ(std::string(ControlsMenu::Actions()[menu.SelectedRow()].m_key), "Game_Reload");
        menu.OnKey("MainMenu_Accept");
        ASSERT_TRUE(menu.IsWaitingForInput());
        sf::Event press = KeyPress(sf::Keyboard::K);
        events.HandleEvent(press);                                   // captured, not dispatched
        EXPECT_FALSE(menu.IsWaitingForInput());
        EXPECT_EQ(FirstCode(events, "Game_Reload"), static_cast<int>(sf::Keyboard::K));
        menu.Close();
    }
    ASSERT_TRUE(fs::exists(EventManager::UserBindingsPath()));
    EventManager reloaded;                                           // a new run
    EXPECT_EQ(FirstCode(reloaded, "Game_Reload"), static_cast<int>(sf::Keyboard::K));
}

TEST_F(RebindingTest, MovementChangesItsReleaseBindingToo) {
    EventManager events;
    SharedContext context;
    context.m_eventManager = &events;
    ControlsMenu menu(&context);
    menu.Open();                                                     // row 0: up
    ASSERT_TRUE(menu.Assign(KeyPress(sf::Keyboard::Up)));
    EXPECT_EQ(FirstCode(events, "Player_Moveup"), static_cast<int>(sf::Keyboard::Up));
    EXPECT_EQ(FirstCode(events, "Player_StopMoveup"), static_cast<int>(sf::Keyboard::Up));
    EXPECT_EQ(events.FindBinding("Player_StopMoveup")->m_events.front().first, EventType::KeyUp);
}

TEST_F(RebindingTest, EscapeCancelsAndResetRestoresDefaults) {
    EventManager events;
    SharedContext context;
    context.m_eventManager = &events;
    ControlsMenu menu(&context);
    menu.Open();
    const int before = FirstCode(events, "Player_Moveup");
    menu.OnKey("MainMenu_Accept");
    sf::Event escape = KeyPress(sf::Keyboard::Escape);
    events.HandleEvent(escape);
    EXPECT_FALSE(menu.IsWaitingForInput());
    EXPECT_EQ(FirstCode(events, "Player_Moveup"), before);

    ASSERT_TRUE(menu.Assign(KeyPress(sf::Keyboard::I)));
    events.SaveUserBindings(ControlsMenu::BindingNames());
    events.ResetBindings(ControlsMenu::BindingNames());
    EXPECT_EQ(FirstCode(events, "Player_Moveup"), before);
    EXPECT_FALSE(fs::exists(EventManager::UserBindingsPath()));
}

TEST_F(RebindingTest, GamepadColumnTakesOnlyPadButtons) {
    EventManager events;
    SharedContext context;
    context.m_eventManager = &events;
    ControlsMenu menu(&context);
    menu.Open();
    for (int i = 0; i < 8; ++i) { menu.OnKey("Key_Down"); }          // Reload
    menu.OnKey("Key_Right");
    EXPECT_FALSE(menu.Assign(KeyPress(sf::Keyboard::K)));
    sf::Event pad{};
    pad.type = sf::Event::JoystickButtonPressed;
    pad.joystickButton.button = 4;
    EXPECT_TRUE(menu.Assign(pad));
    EXPECT_EQ(FirstCode(events, "Pad_Reload"), 4);
}
