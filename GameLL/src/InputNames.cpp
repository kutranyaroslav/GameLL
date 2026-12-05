#include "InputNames.h"

#include <SFML/Window/Event.hpp>
#include <algorithm>
#include <cctype>
#include <utility>
#include <vector>

namespace {
    using Named = std::pair<const char *, int>;

    // Names accepted in binding_config.cfg; the first name of a code is used for display.
    const std::vector<Named> &KeyNames() {
        static const std::vector<Named> names = [] {
            std::vector<Named> list;
            static const char *letters[] = {"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R",
                                            "S","T","U","V","W","X","Y","Z"};
            for (int i = 0; i < 26; ++i) { list.push_back({letters[i], sf::Keyboard::A + i}); }
            static const char *digits[] = {"0","1","2","3","4","5","6","7","8","9"};
            for (int i = 0; i < 10; ++i) { list.push_back({digits[i], sf::Keyboard::Num0 + i}); }
            static const char *digitNames[] = {"Num0","Num1","Num2","Num3","Num4","Num5","Num6","Num7","Num8","Num9"};
            for (int i = 0; i < 10; ++i) { list.push_back({digitNames[i], sf::Keyboard::Num0 + i}); }
            static const char *functions[] = {"F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12","F13",
                                              "F14","F15"};
            for (int i = 0; i < 15; ++i) { list.push_back({functions[i], sf::Keyboard::F1 + i}); }
            static const char *numpad[] = {"Numpad0","Numpad1","Numpad2","Numpad3","Numpad4","Numpad5","Numpad6",
                                           "Numpad7","Numpad8","Numpad9"};
            for (int i = 0; i < 10; ++i) { list.push_back({numpad[i], sf::Keyboard::Numpad0 + i}); }
            const Named rest[] = {
                {"Escape", sf::Keyboard::Escape}, {"Esc", sf::Keyboard::Escape},
                {"Left Ctrl", sf::Keyboard::LControl}, {"LCtrl", sf::Keyboard::LControl}, {"LControl", sf::Keyboard::LControl},
                {"Left Shift", sf::Keyboard::LShift}, {"LShift", sf::Keyboard::LShift},
                {"Left Alt", sf::Keyboard::LAlt}, {"LAlt", sf::Keyboard::LAlt},
                {"Right Ctrl", sf::Keyboard::RControl}, {"RCtrl", sf::Keyboard::RControl}, {"RControl", sf::Keyboard::RControl},
                {"Right Shift", sf::Keyboard::RShift}, {"RShift", sf::Keyboard::RShift},
                {"Right Alt", sf::Keyboard::RAlt}, {"RAlt", sf::Keyboard::RAlt},
                {"Space", sf::Keyboard::Space}, {"Enter", sf::Keyboard::Enter}, {"Return", sf::Keyboard::Enter},
                {"Backspace", sf::Keyboard::Backspace}, {"Tab", sf::Keyboard::Tab},
                {"Page Up", sf::Keyboard::PageUp}, {"PageUp", sf::Keyboard::PageUp},
                {"Page Down", sf::Keyboard::PageDown}, {"PageDown", sf::Keyboard::PageDown},
                {"Home", sf::Keyboard::Home}, {"End", sf::Keyboard::End}, {"Insert", sf::Keyboard::Insert},
                {"Delete", sf::Keyboard::Delete}, {"Up", sf::Keyboard::Up}, {"Down", sf::Keyboard::Down},
                {"Left", sf::Keyboard::Left}, {"Right", sf::Keyboard::Right}, {"~", sf::Keyboard::Tilde},
                {"Tilde", sf::Keyboard::Tilde}, {",", sf::Keyboard::Comma}, {"Comma", sf::Keyboard::Comma},
                {".", sf::Keyboard::Period}, {"Period", sf::Keyboard::Period}, {"/", sf::Keyboard::Slash},
                {"Slash", sf::Keyboard::Slash}, {";", sf::Keyboard::Semicolon}, {"Semicolon", sf::Keyboard::Semicolon},
                {"'", sf::Keyboard::Quote}, {"Quote", sf::Keyboard::Quote}, {"[", sf::Keyboard::LBracket},
                {"LBracket", sf::Keyboard::LBracket}, {"]", sf::Keyboard::RBracket}, {"RBracket", sf::Keyboard::RBracket},
                {"\\\\", sf::Keyboard::Backslash}, {"Backslash", sf::Keyboard::Backslash}, {"=", sf::Keyboard::Equal},
                {"Equal", sf::Keyboard::Equal}, {"-", sf::Keyboard::Hyphen}, {"Minus", sf::Keyboard::Hyphen},
                {"Numpad+", sf::Keyboard::Add}, {"Add", sf::Keyboard::Add}, {"Numpad-", sf::Keyboard::Subtract},
                {"Subtract", sf::Keyboard::Subtract}, {"Numpad*", sf::Keyboard::Multiply},
                {"Multiply", sf::Keyboard::Multiply}, {"Numpad/", sf::Keyboard::Divide}, {"Divide", sf::Keyboard::Divide},
                {"Pause", sf::Keyboard::Pause}, {"Menu", sf::Keyboard::Menu},
            };
            list.insert(list.end(), std::begin(rest), std::end(rest));
            return list;
        }();
        return names;
    }

    const std::vector<Named> &MouseNames() {
        static const std::vector<Named> names = {
            {"Left mouse", sf::Mouse::Left}, {"Left", sf::Mouse::Left}, {"Right mouse", sf::Mouse::Right},
            {"Right", sf::Mouse::Right}, {"Middle mouse", sf::Mouse::Middle}, {"Middle", sf::Mouse::Middle},
            {"Mouse 4", sf::Mouse::XButton1}, {"X1", sf::Mouse::XButton1}, {"Mouse 5", sf::Mouse::XButton2},
            {"X2", sf::Mouse::XButton2},
        };
        return names;
    }

    const std::vector<Named> &PadNames() {
        static const std::vector<Named> names = {
            {"Pad A", 0}, {"A", 0}, {"Pad B", 1}, {"B", 1}, {"Pad X", 2}, {"X", 2}, {"Pad Y", 3}, {"Y", 3},
            {"Pad LB", 4}, {"LB", 4}, {"Pad RB", 5}, {"RB", 5}, {"Pad Back", 6}, {"Back", 6},
            {"Pad Start", 7}, {"Start", 7}, {"Pad LS", 8}, {"LS", 8}, {"Pad RS", 9}, {"RS", 9},
        };
        return names;
    }

    std::string Lower(std::string i_text) {
        std::transform(i_text.begin(), i_text.end(), i_text.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return i_text;
    }

    bool IsNumber(const std::string &i_text) {
        if (i_text.empty()) { return false; }
        const std::size_t start = i_text[0] == '-' ? 1 : 0;
        return start < i_text.size() && std::all_of(i_text.begin() + static_cast<long>(start), i_text.end(),
                                                    [](unsigned char c) { return std::isdigit(c); });
    }

    int Find(const std::vector<Named> &i_names, const std::string &i_name) {
        const std::string wanted = Lower(i_name);
        for (const auto &[name, code]: i_names) {
            if (Lower(name) == wanted) { return code; }
        }
        return -1;
    }

    // SFML's realtime pseudo-events follow the real ones (see EventManager.h).
    constexpr int RealtimeKey = sf::Event::Count + 1;
    constexpr int RealtimeMouse = sf::Event::Count + 2;
}

namespace InputNames {
    int EventFromName(const std::string &i_name) {
        if (IsNumber(i_name)) { return std::stoi(i_name); }
        static const std::vector<Named> events = {
            {"KeyDown", sf::Event::KeyPressed}, {"KeyUp", sf::Event::KeyReleased},
            {"MouseDown", sf::Event::MouseButtonPressed}, {"MouseUp", sf::Event::MouseButtonReleased},
            {"PadDown", sf::Event::JoystickButtonPressed}, {"PadUp", sf::Event::JoystickButtonReleased},
            {"Wheel", sf::Event::MouseWheelMoved}, {"Key", RealtimeKey}, {"Mouse", RealtimeMouse},
        };
        return Find(events, i_name);
    }

    Device DeviceOfEvent(int i_event) {
        switch (i_event) {
            case sf::Event::KeyPressed:
            case sf::Event::KeyReleased:
            case RealtimeKey:
                return Device::Keyboard;
            case sf::Event::MouseButtonPressed:
            case sf::Event::MouseButtonReleased:
            case RealtimeMouse:
                return Device::Mouse;
            case sf::Event::JoystickButtonPressed:
            case sf::Event::JoystickButtonReleased:
                return Device::Pad;
            default:
                return Device::None;
        }
    }

    int CodeFromName(Device i_device, const std::string &i_name) {
        // Numbers are SFML codes (17 is R), as in older binding files; digit keys are Num0..Num9.
        if (IsNumber(i_name)) { return std::stoi(i_name); }
        switch (i_device) {
            case Device::Keyboard: return Find(KeyNames(), i_name);
            case Device::Mouse: return Find(MouseNames(), i_name);
            case Device::Pad: return Find(PadNames(), i_name);
            default: return -1;
        }
    }

    std::string DisplayName(Device i_device, int i_code) {
        const std::vector<Named> *names = i_device == Device::Keyboard ? &KeyNames()
                                          : i_device == Device::Mouse ? &MouseNames()
                                          : i_device == Device::Pad ? &PadNames() : nullptr;
        if (names) {
            for (const auto &[name, code]: *names) {
                if (code == i_code) { return name; }
            }
        }
        return "#" + std::to_string(i_code);
    }
}
