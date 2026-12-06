#include "State_MainMenu.h"
#include "GUI_Manager.h"
#include "GUI_MenuOption.h"
#include "GUI_CameraFeed.h"
#include "SoundManager.h"
#include "Settings.h"
#include "Gamepad.h"
#include <cstring>
#include "Utilitites.h"
#include "World.h"
#include "MapGenerator.h"
#include <filesystem>
#include <algorithm>
#include <SFML/Audio/Listener.hpp>

namespace {
    // The first mainRows rows belong to the main page, the rest to Settings.
    enum Row { NewGame, MapChoice, Continue, SettingsPage, Quit, Fullscreen, Sound, VSync, ImageStyle, ControlsPage, Editor, Back, RowCount };

    constexpr int mainRows = 5;
    constexpr const char *elements[] = {
        "Play", "Map", "Continue", "Settings", "Quit", "Fullscreen", "Sound", "VSync", "ImageStyle", "Controls", "Developement",
        "Back"
    };
    static_assert(sizeof(elements) / sizeof(elements[0]) == RowCount, "one element per row");
    constexpr const char *bindings[] = {
        "MainMenu_Play", "MainMenu_Map", "MainMenu_Continue", "MainMenu_Settings", "MainMenu_Quit",
        "MainMenu_Fullscreen", "MainMenu_Sound", "MainMenu_VSync", "MainMenu_ImageStyle", "MainMenu_Controls", "MainMenu_Dev",
        "MainMenu_Back", "Key_Up", "Key_Down", "Key_Left", "Key_Right", "MainMenu_Accept", "Key_Escape", "Pad_Accept",
        "Pad_Back", "Mouse_Left"
    };

    int PageStart(bool i_settings) { return i_settings ? mainRows : 0; }
    int PageRows(bool i_settings) { return i_settings ? RowCount - mainRows : mainRows; }
}

State_MainMenu::State_MainMenu(StateManager *manager) : BaseState(manager),
                                                         m_controls(manager->GetSharedContext()) {
}

void State_MainMenu::OpenControls() {
    for (auto *option: m_options) {
        if (option) { option->SetActive(false); }
    }
    if (auto *monitor = m_menu ? m_menu->GetElement("Monitor") : nullptr) { monitor->SetActive(false); }
    m_controls.Open();
}

void State_MainMenu::CloseControls() {
    m_controls.Close();
    if (auto *monitor = m_menu ? m_menu->GetElement("Monitor") : nullptr) { monitor->SetActive(true); }
    SetPage(true);
    Select(ControlsPage);
}

void State_MainMenu::DrawAboveGUI() {
    if (!m_controls.IsOpen()) { return; }
    auto *window = m_stateManager->GetSharedContext()->m_wind;
    m_controls.Draw(*window->GetRenderWindow(), *window->GetUIView());
}

void State_MainMenu::onCreate() {
    m_state = StateType::MainMenu;
    auto *context = m_stateManager->GetSharedContext();
    auto *gui = context->m_guiManager;
    if (!gui->GetInterface(m_state, "MainMenu")) {
        gui->LoadInterface(m_state, "MainMenu.interface", "MainMenu");
    }
    m_menu = gui->GetInterface(m_state, "MainMenu");
    if (m_menu) {
        for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
            m_options[i] = dynamic_cast<GUI_MenuOption *>(m_menu->GetElement(elements[i]));
        }
    }
    for (const char *name: bindings) {
        context->m_eventManager->AddCallback(m_state, name, &State_MainMenu::React, this);
    }
}

void State_MainMenu::onDestroy() {
    m_controls.Close();
    auto *events = m_stateManager->GetSharedContext()->m_eventManager;
    for (const char *name: bindings) { events->RemoveCallback(m_state, name); }
}

void State_MainMenu::Activate() {
    if (!m_menu) { return; }
    auto *context = m_stateManager->GetSharedContext();
    auto *window = context->m_wind;
    const auto size = window->GetWindowSize();
    const auto design = window->GetWindowedSize();
    if (size.x && size.y && design.x && design.y) {
        m_menu->OnResize({float(size.x) / design.x, float(size.y) / design.y});
        OnResize(size);
    }
    m_mouse = sf::Mouse::getPosition(*window->GetRenderWindow());
    SetPage(false);
    if (auto *monitor = dynamic_cast<GUI_CameraFeed *>(m_menu->GetElement("Monitor"))) {
        monitor->Restart();
    }
    context->m_soundManager->PlayMusic("WeakSignalAmbience", 100.f, true);
}

void State_MainMenu::OnResize(const sf::Vector2u &size) {
    if (!m_menu || !size.x || !size.y) { return; }
    // GUI_Manager already scales the entire 1920x1080 interface uniformly.
    m_menu->SetPosition((sf::Vector2f(size) - m_menu->GetSize()) * .5f);
}

void State_MainMenu::SetPage(bool settings) {
    m_settings = settings;
    m_pending = -1;
    const bool running = m_stateManager->HasState(StateType::Game);
    for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
        auto *option = m_options[i];
        if (!option) { continue; }
        option->SetState(GUI_ElementState::Neutral);
        option->SetActive((i >= mainRows) == settings);
        option->SetAvailable((i != Continue || running) && (i != NewGame || !running) && (i != MapChoice || !running));
    }
    Select(settings ? Fullscreen : (running ? Continue : NewGame));
    if (settings) { RefreshSettings(); }
    RefreshMap();
}

std::vector<std::string> State_MainMenu::AvailableMaps() {
    std::vector<std::string> maps;
    std::error_code error;
    const std::filesystem::path folder(Utils::GetWorkingDirectory() + "Assets/maps");
    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        if (it->path().extension() == ".map") { maps.push_back(it->path().stem().string()); }
    }
    // The random map is generated when a game starts, whether or not one was made before.
    if (std::find(maps.begin(), maps.end(), MapGenerator::RandomMapName) == maps.end()) {
        maps.emplace_back(MapGenerator::RandomMapName);
    }
    std::sort(maps.begin(), maps.end());
    return maps;
}

void State_MainMenu::RefreshMap() {
    if (!m_options[MapChoice]) { return; }
    const std::string &map = m_stateManager->GetSharedContext()->m_world->GetStartMap();
    if (map == MapGenerator::RandomMapName) {
        m_options[MapChoice]->SetSuffix(u8"   [\u0421\u043B\u0443\u0447\u0430\u0439\u043D\u0430\u044F]");
    } else {
        m_options[MapChoice]->SetSuffix("   [" + map + "]");
    }
}

void State_MainMenu::Select(int index) {
    if (index < 0 || index >= static_cast<int>(m_options.size()) || !m_options[index] ||
        !m_options[index]->GetActive() || !m_options[index]->IsAvailable()) { return; }
    if (m_selected >= 0) { m_options[m_selected]->SetSelected(false); }
    m_selected = index;
    m_options[index]->SetSelected(true);
}

void State_MainMenu::RefreshSettings() {
    if (m_options[Fullscreen]) {
        m_options[Fullscreen]->SetSuffix(
            m_stateManager->GetSharedContext()->m_wind->IsFullScreen() ? "   [+]" : "   [ ]");
    }
    if (m_options[Sound]) {
        const auto volume = static_cast<int>(sf::Listener::getGlobalVolume() + .5f);
        m_options[Sound]->SetSuffix("   " + std::to_string(volume) + "%");
    }
    if (m_options[ImageStyle]) {
        static const char *labels[] = {u8"   [\u041A\u043B\u0430\u0441\u0441\u0438\u043A\u0430]", u8"   [\u0420\u0435\u0430\u043B\u0438\u0437\u043C]", u8"   [\u0420\u0435\u0442\u0440\u043E]"};
        const int style = static_cast<int>(m_stateManager->GetSharedContext()->m_wind->GetImageStyle());
        m_options[ImageStyle]->SetSuffix(labels[std::clamp(style, 0, 2)]);
    }
    if (m_options[VSync]) {
        m_options[VSync]->SetSuffix(
            m_stateManager->GetSharedContext()->m_wind->IsVerticalSync() ? "   [+]" : "   [ ]");
    }
}

void State_MainMenu::React(EventDetails *event) {
    if (!m_menu || m_pending >= 0) { return; }
    const auto &name = event->m_name;
    if (m_controls.IsOpen()) {
        if (name == "Mouse_Left") {
            auto *window = m_stateManager->GetSharedContext()->m_wind;
            const auto pixel = sf::Mouse::getPosition(*window->GetRenderWindow());
            m_controls.OnClick(window->GetRenderWindow()->mapPixelToCoords(pixel, *window->GetUIView()));
        } else {
            m_controls.OnKey(name);
        }
        return;
    }
    if (name == "Mouse_Left" || name == "Key_Left" || name == "Key_Right") { return; }
    if (name == "Key_Up" || name == "Key_Down") {
        Navigate(name == "Key_Up" ? -1 : 1);
    } else if (name == "MainMenu_Accept" || name == "Pad_Accept") {
        m_pending = m_selected;
    } else if (name == "Key_Escape" || name == "Pad_Back") {
        if (m_settings) { m_pending = Back; }
    } else {
        for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
            if (event->m_guiElement == elements[i] && m_options[i] &&
                m_options[i]->GetActive() && m_options[i]->IsAvailable()) {
                Select(i);
                m_pending = i;
                break;
            }
        }
    }
}

void State_MainMenu::Navigate(int step) {
    const int start = PageStart(m_settings);
    const int rows = PageRows(m_settings);
    for (int hop = 1; hop <= rows; ++hop) {
        const int index = start + (m_selected - start + hop * step + 2 * rows) % rows;
        if (m_options[index] && m_options[index]->IsAvailable()) {
            Select(index);
            break;
        }
    }
}

void State_MainMenu::NavigateWithStick(float seconds) {
    auto *window = m_stateManager->GetSharedContext()->m_wind;
    if (!window->IsFocused()) { return; }
    const float y = Gamepad::ReadMovement(0.5f).y;
    const int direction = y < 0.f ? -1 : (y > 0.f ? 1 : 0);
    if (direction == 0) {
        m_stickDirection = 0;
        return;
    }
    // One step when the stick is pushed, then repeats while it is held.
    m_stickRepeat -= seconds;
    if (direction != m_stickDirection || m_stickRepeat <= 0.f) {
        m_stickRepeat = direction != m_stickDirection ? 0.4f : 0.15f;
        m_stickDirection = direction;
        if (m_controls.IsOpen()) {
            m_controls.OnKey(direction < 0 ? "Key_Up" : "Key_Down");
        } else {
            Navigate(direction);
        }
    }
}

void State_MainMenu::Update(const sf::Time &elapsed) {
    if (!m_menu) { return; }
    if (m_controls.IsOpen()) {
        if (m_controls.WantsClose()) {
            CloseControls();
            return;
        }
        NavigateWithStick(elapsed.asSeconds());
        auto *window = m_stateManager->GetSharedContext()->m_wind;
        const auto pixel = sf::Mouse::getPosition(*window->GetRenderWindow());
        if (pixel != m_mouse) {
            m_mouse = pixel;
            m_controls.OnMouseMove(window->GetRenderWindow()->mapPixelToCoords(pixel, *window->GetUIView()));
        }
        return;
    }
    if (m_pending >= 0) {
        const int action = m_pending;
        m_pending = -1;
        RunSelection(action);
        return;
    }
    NavigateWithStick(elapsed.asSeconds());
    if (m_settings) { RefreshSettings(); }
    auto *window = m_stateManager->GetSharedContext()->m_wind;
    const auto pixel = sf::Mouse::getPosition(*window->GetRenderWindow());
    // A stationary pointer must not steal selection from the arrow keys.
    if (pixel == m_mouse) { return; }
    m_mouse = pixel;
    const auto point = window->GetRenderWindow()->mapPixelToCoords(pixel, *window->GetUIView());
    for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
        if (m_options[i] && m_options[i]->GetActive() && m_options[i]->IsInside(point)) {
            Select(i);
            break;
        }
    }
}

void State_MainMenu::RunSelection(int index) {
    if (!m_options[index] || !m_options[index]->GetActive() || !m_options[index]->IsAvailable()) { return; }
    auto *window = m_stateManager->GetSharedContext()->m_wind;
    switch (index) {
        case NewGame:
        case Continue: m_stateManager->SwitchTo(StateType::Game);
            break;
        case MapChoice: {
            // Cycles the maps in Assets/maps; the next new game starts on it.
            const auto maps = AvailableMaps();
            if (maps.empty()) { break; }
            World *world = m_stateManager->GetSharedContext()->m_world;
            auto at = std::find(maps.begin(), maps.end(), world->GetStartMap());
            const std::size_t next = at == maps.end() ? 0 : (static_cast<std::size_t>(at - maps.begin()) + 1) % maps.size();
            world->SetStartMap(maps[next]);
            RefreshMap();
            break;
        }
        case SettingsPage: SetPage(true);
            break;
        case Quit: window->Close();
            break;
        case Fullscreen: {
            window->ToggleFullScreen(nullptr);
            Settings &settings = Settings::Get();
            settings.m_fullscreen = window->IsFullScreen();
            settings.Save();
            RefreshSettings();
            break;
        }
        case Sound: {
            // Steps down 100, 75, 50, 25, 0 and back to 100.
            const int volume = static_cast<int>(sf::Listener::getGlobalVolume() + .5f);
            const int next = volume <= 0 ? 100 : ((volume - 1) / 25) * 25;
            sf::Listener::setGlobalVolume(static_cast<float>(next));
            Settings &settings = Settings::Get();
            settings.m_volume = next;
            settings.Save();
            RefreshSettings();
            break;
        }
        case ImageStyle: {
            // Cycles Retro -> Realistic -> Classic -> Retro.
            const int current = static_cast<int>(window->GetImageStyle());
            const int next = current == 0 ? 2 : current - 1;
            window->SetImageStyle(static_cast<Window::ImageStyle>(next));
            Settings &settings = Settings::Get();
            settings.m_imageStyle = next;
            settings.Save();
            RefreshSettings();
            break;
        }
        case VSync: {
            Settings &settings = Settings::Get();
            settings.m_verticalSync = !window->IsVerticalSync();
            window->SetFramePacing(settings.m_verticalSync, settings.m_frameLimit);
            settings.Save();
            RefreshSettings();
            break;
        }
        case ControlsPage: OpenControls();
            break;
        case Editor: m_stateManager->SwitchTo(StateType::Developement);
            break;
        case Back: SetPage(false);
            break;
    }
}
