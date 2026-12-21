#include "dev/Profiler.h"
#include "EventManager.h"
#include "StateManager.h"
#include "InputNames.h"
#include "Settings.h"
#include <filesystem>
#include <memory>

EventManager::EventManager() {
    m_hasFocus = true;
    LoadBindings();
}

EventManager::~EventManager() {
    for (auto &itr: m_bindings) {
        delete itr.second;
        itr.second = nullptr;
    }
}

bool EventManager::AddBinding(Binding *i_binding) {
    if (m_bindings.find(i_binding->m_name) != m_bindings.end()) {
        return false;
    } else {
        return m_bindings.emplace(i_binding->m_name, i_binding).second;
    }
}

bool EventManager::RemoveBinding(std::string i_name) {
    auto itr = m_bindings.find(i_name);
    if (itr == m_bindings.end()) { return false; }
    delete itr->second;
    m_bindings.erase(itr);
    return true;
}

// EventManager.cpp
bool EventManager::AddDynamicBinding(const std::string &i_name, EventType i_type,
                                     const std::string &i_interface, const std::string &i_element) {
    if (m_bindings.find(i_name) != m_bindings.end()) { return false; }

    Binding *bind = new Binding(i_name);

    GUI_Event guiEvent;
    guiEvent.m_interface = i_interface;
    guiEvent.m_element = i_element;

    bind->BindEvent(i_type, EventInfo(guiEvent));

    if (!AddBinding(bind)) {
        delete bind;
        return false;
    }
    return true;
}

//handling of main events 
void EventManager::HandleEvent(sf::Event &i_event) {
    GAMELL_PROFILE_FUNCTION();
    if (m_capture && (i_event.type == sf::Event::KeyPressed || i_event.type == sf::Event::MouseButtonPressed ||
                      i_event.type == sf::Event::JoystickButtonPressed)) {
        auto capture = std::move(m_capture);
        m_capture = nullptr;
        // Not done yet (an input it does not take): keep waiting, unless it started
        // another capture itself.
        if (!capture(i_event) && !m_capture) { m_capture = std::move(capture); }
        return;
    }
    for (auto &b_itr: m_bindings) {
        Binding *bind = b_itr.second;
        for (auto &e_itr: bind->m_events) {
            EventType sfmlEvent = (EventType) i_event.type;
            if (e_itr.first == EventType::GUI_Click || e_itr.first == EventType::GUI_Release ||
                e_itr.first == EventType::GUI_Hover || e_itr.first == EventType::GUI_Leave) {
                continue;
            }
            if (e_itr.first != sfmlEvent) { continue; }
            if (sfmlEvent == EventType::KeyDown || sfmlEvent == EventType::KeyUp) {
                if (e_itr.second.m_code == i_event.key.code) {
                    if (bind->m_details.m_keyCode != -1) {
                        bind->m_details.m_keyCode = e_itr.second.m_code;
                    }
                    ++(bind->c);
                    break;
                }
            } else if (sfmlEvent == EventType::JButtonDown || sfmlEvent == EventType::JButtonUp) {
                // Match the button: the generic branch below would fire on every button.
                if (e_itr.second.m_code == static_cast<int>(i_event.joystickButton.button)) {
                    ++(bind->c);
                    break;
                }
            } else if (sfmlEvent == EventType::MButtonDown || sfmlEvent == EventType::MButtonUp) {
                if (e_itr.second.m_code == i_event.mouseButton.button) {
                    bind->m_details.m_mouse.x = i_event.mouseButton.x;
                    bind->m_details.m_mouse.y = i_event.mouseButton.y;
                    if (bind->m_details.m_keyCode != -1) {
                        bind->m_details.m_keyCode = e_itr.second.m_code;
                    }
                    ++(bind->c);
                    break;
                }
            } else {
                if (sfmlEvent == EventType::MouseWheel) {
                    bind->m_details.mouseWheelDelta = i_event.mouseWheel.delta;
                } else if (sfmlEvent == EventType::WindowResize) {
                    bind->m_details.m_size.x = i_event.size.width;
                    bind->m_details.m_size.y = i_event.size.height;
                } else if (sfmlEvent == EventType::TextEntered) {
                    bind->m_details.m_textEntered = i_event.text.unicode;
                }
                ++(bind->c);
            }
        }
    }
}

void EventManager::HandleEvent(GUI_Event &i_event) {
    GAMELL_PROFILE_FUNCTION();
    for (auto &b_itr: m_bindings) {
        Binding *b = b_itr.second;
        for (auto &e_itr: b->m_events) {
            EventType sfmlEvent = (EventType) i_event.m_type;
            if (e_itr.first != EventType::GUI_Click && e_itr.first != EventType::GUI_Release &&
                e_itr.first != EventType::GUI_Hover && e_itr.first != EventType::GUI_Leave) {
                continue;
            }
            if ((e_itr.first == EventType::GUI_Click && i_event.m_type != GUI_EventType::Click) ||
                (e_itr.first == EventType::GUI_Release && i_event.m_type != GUI_EventType::Release) ||
                (e_itr.first == EventType::GUI_Hover && i_event.m_type != GUI_EventType::Hover) ||
                (e_itr.first == EventType::GUI_Leave && i_event.m_type != GUI_EventType::Leave)) {
                continue;
            }
            if (e_itr.second.m_guiEvent.m_interface != i_event.m_interface ||
                e_itr.second.m_guiEvent.m_element != i_event.m_element) {
                continue;
            }
            b->m_details.m_guiInterface = i_event.m_interface;
            b->m_details.m_guiElement = i_event.m_element;
            ++(b)->c;
        }
    }
}

void EventManager::Update() {
    GAMELL_PROFILE_SCOPE("Input / update bindings");
    if (!m_hasFocus) { return; }
    for (auto &b_itr: m_bindings) {
        Binding *bind = b_itr.second;
        for (auto &e_itr: bind->m_events) {
            switch (e_itr.first) {
                case EventType::Keyboard:
                    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key(e_itr.second.m_code))) {
                        if (bind->m_details.m_keyCode != -1) {
                            bind->m_details.m_keyCode = e_itr.second.m_code;
                        }
                        ++(bind->c);
                    }
                    break;
                case EventType::Mouse:
                    if (sf::Mouse::isButtonPressed(sf::Mouse::Button(e_itr.second.m_code))) {
                        if (bind->m_details.m_keyCode != -1) {
                            bind->m_details.m_keyCode = e_itr.second.m_code;
                        }
                        ++(bind->c);
                    }
                    break;
                case EventType::Joystick:
                    //up to expansion
                    break;
            }
        }
        if (bind->m_events.size() == bind->c) {
            // StateType(0) holds the global callbacks: do not run them twice when no
            // state is current yet.
            auto stateCallbacks = m_currentState == StateType(0) ? m_callbacks.end()
                                                                  : m_callbacks.find(m_currentState);
            auto otherCallbacks = m_callbacks.find(StateType(0));

            if (stateCallbacks != m_callbacks.end()) {
                auto callitr = stateCallbacks->second.find(bind->m_name);
                if (callitr != stateCallbacks->second.end()) {
                    callitr->second(&bind->m_details);
                }
            }
            if (otherCallbacks != m_callbacks.end()) {
                auto callitr = otherCallbacks->second.find(bind->m_name);
                if (callitr != otherCallbacks->second.end()) {
                    callitr->second(&bind->m_details);
                }
            }
        }
        bind->c = 0;
        bind->m_details.Clear();
    }
}

Binding *EventManager::ParseBinding(const std::string &i_line, std::string &o_error) {
    o_error.clear();
    std::string line = i_line;
    if (!line.empty() && line.back() == '\r') { line.pop_back(); }
    std::stringstream fields(line);
    std::string name;
    if (!(fields >> name) || name[0] == '|' || name[0] == '#') { return nullptr; }
    auto binding = std::make_unique<Binding>(name);
    std::string token;
    while (fields >> token) {
        const auto colon = token.find(':');
        if (colon == std::string::npos) {
            o_error = name + ": expected <event>:<code>, got " + token;
            return nullptr;
        }
        const int eventNumber = InputNames::EventFromName(token.substr(0, colon));
        if (eventNumber < 0) {
            o_error = name + ": unknown event " + token.substr(0, colon);
            return nullptr;
        }
        const EventType type = static_cast<EventType>(eventNumber);
        EventInfo info;
        const std::string rest = token.substr(colon + 1);
        if (type == EventType::GUI_Click || type == EventType::GUI_Release ||
            type == EventType::GUI_Hover || type == EventType::GUI_Leave) {
            const auto second = rest.find(':');
            info.m_guiEvent.m_interface = rest.substr(0, second);
            if (second != std::string::npos) { info.m_guiEvent.m_element = rest.substr(second + 1); }
        } else {
            const int code = InputNames::CodeFromName(InputNames::DeviceOfEvent(eventNumber), rest);
            if (code < 0) {
                o_error = name + ": unknown input " + rest;
                return nullptr;
            }
            info.m_code = code;
        }
        binding->BindEvent(type, info);
    }
    if (binding->m_events.empty()) {
        o_error = name + ": no events";
        return nullptr;
    }
    return binding.release();
}

void EventManager::LoadBindings() {
    GAMELL_PROFILE_FUNCTION();
    std::ifstream bindings(Utils::GetWorkingDirectory() + "nav/binding_config.cfg");
    if (!bindings.is_open()) {
        std::cerr << "! Can not open nav/binding_config.cfg: no controls are bound" << std::endl;
        return;
    }
    std::string line;
    while (std::getline(bindings, line)) {
        std::string error;
        Binding *binding = ParseBinding(line, error);
        if (!error.empty()) { std::cerr << "! binding_config.cfg: " << error << std::endl; }
        if (binding && !AddBinding(binding)) { delete binding; }
    }
    LoadUserBindings();
}

std::string EventManager::UserBindingsPath() {
    return (std::filesystem::path(Settings::FilePath()).parent_path() / "bindings.cfg").string();
}

void EventManager::LoadUserBindings() {
    std::ifstream file(UserBindingsPath());
    std::string line;
    while (std::getline(file, line)) {
        std::string error;
        std::unique_ptr<Binding> parsed(ParseBinding(line, error));
        if (!parsed) { continue; }
        SetBindingEvents(parsed->m_name, parsed->m_events);
    }
}

bool EventManager::SetBindingEvents(const std::string &i_name, const Events &i_events) {
    const auto found = m_bindings.find(i_name);
    if (found == m_bindings.end()) { return false; }
    found->second->m_events = i_events;
    found->second->c = 0;
    return true;
}

bool EventManager::SaveUserBindings(const std::vector<std::string> &i_names) const {
    if (!Settings::Get().IsSavingEnabled()) { return false; }
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(UserBindingsPath()).parent_path(), error);
    std::ofstream file(UserBindingsPath(), std::ios::trunc);
    if (!file) { return false; }
    file << "|Controls changed in Settings > Controls. Delete this file to go back to the defaults.\n";
    for (const std::string &name: i_names) {
        const Binding *binding = FindBinding(name);
        if (!binding || binding->m_events.empty()) { continue; }
        file << name;
        for (const auto &event: binding->m_events) {
            file << ' ' << static_cast<int>(event.first) << ':' << event.second.m_code;
        }
        file << '\n';
    }
    return static_cast<bool>(file);
}

void EventManager::ResetBindings(const std::vector<std::string> &i_names) {
    std::ifstream defaults(Utils::GetWorkingDirectory() + "nav/binding_config.cfg");
    std::string line;
    while (std::getline(defaults, line)) {
        std::string error;
        std::unique_ptr<Binding> parsed(ParseBinding(line, error));
        if (!parsed || std::find(i_names.begin(), i_names.end(), parsed->m_name) == i_names.end()) { continue; }
        SetBindingEvents(parsed->m_name, parsed->m_events);
    }
    if (!Settings::Get().IsSavingEnabled()) { return; }
    std::error_code error;
    std::filesystem::remove(UserBindingsPath(), error);
}

void EventManager::setFocus(bool i_focus) {
    m_hasFocus = i_focus;
}

void EventManager::SetCurrentState(const StateType &i_type) {
    m_currentState = i_type;
}

void EventManager::SetContext(SharedContext *i_context) {
    m_context = i_context;
}
