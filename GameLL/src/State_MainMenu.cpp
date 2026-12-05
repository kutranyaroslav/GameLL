#include "State_MainMenu.h"
#include "GUI_Manager.h"
#include "GUI_MenuOption.h"
#include "GUI_CameraFeed.h"
#include "SoundManager.h"
#include <SFML/Audio/Listener.hpp>

namespace {
    // The first four rows belong to the main page, the rest to Settings.
    enum Row { NewGame, Continue, Settings, Quit, Fullscreen, Sound, Editor, Back };

    constexpr int rowsPerPage = 4;
    constexpr const char *elements[] = {
        "Play", "Continue", "Settings", "Quit", "Fullscreen", "Sound", "Developement", "Back"
    };
    constexpr const char *bindings[] = {
        "MainMenu_Play", "MainMenu_Continue", "MainMenu_Settings", "MainMenu_Quit",
        "MainMenu_Fullscreen", "MainMenu_Sound", "MainMenu_Dev", "MainMenu_Back",
        "Key_Up", "Key_Down", "MainMenu_Accept", "Key_Escape"
    };
}

State_MainMenu::State_MainMenu(StateManager *manager) : BaseState(manager) {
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
        option->SetActive((i >= rowsPerPage) == settings);
        option->SetAvailable((i != Continue || running) && (i != NewGame || !running));
    }
    Select(settings ? Fullscreen : (running ? Continue : NewGame));
    if (settings) { RefreshSettings(); }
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
}

void State_MainMenu::React(EventDetails *event) {
    if (!m_menu || m_pending >= 0) { return; }
    const auto &name = event->m_name;
    if (name == "Key_Up" || name == "Key_Down") {
        const int start = m_settings ? rowsPerPage : 0;
        const int step = name == "Key_Up" ? -1 : 1;
        for (int hop = 1; hop <= rowsPerPage; ++hop) {
            const int index = start + (m_selected - start + hop * step + 2 * rowsPerPage) % rowsPerPage;
            if (m_options[index] && m_options[index]->IsAvailable()) {
                Select(index);
                break;
            }
        }
    } else if (name == "MainMenu_Accept") {
        m_pending = m_selected;
    } else if (name == "Key_Escape") {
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

void State_MainMenu::Update(const sf::Time &) {
    if (!m_menu) { return; }
    if (m_pending >= 0) {
        const int action = m_pending;
        m_pending = -1;
        RunSelection(action);
        return;
    }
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
        case Settings: SetPage(true);
            break;
        case Quit: window->Close();
            break;
        case Fullscreen: window->ToggleFullScreen(nullptr);
            RefreshSettings();
            break;
        case Sound: {
            const float volume = sf::Listener::getGlobalVolume();
            if (volume > 0.f) { m_audibleVolume = volume; }
            sf::Listener::setGlobalVolume(volume > 0.f ? 0.f : m_audibleVolume);
            RefreshSettings();
            break;
        }
        case Editor: m_stateManager->SwitchTo(StateType::Developement);
            break;
        case Back: SetPage(false);
            break;
    }
}
