#pragma once
#include "StateManager.h"
#include "ControlsMenu.h"
#include <array>
#include <string>
#include <vector>

class GUI_Interface;
class GUI_MenuOption;

class State_MainMenu : public BaseState {
public:
    explicit State_MainMenu(StateManager *manager);

    void onCreate() override;

    void onDestroy() override;

    void Activate() override;

    void Deactivate() override {
    }

    void Draw() override {
    }

    void DrawAboveGUI() override;

    void Update(const sf::Time &elapsed) override;

    void OnResize(const sf::Vector2u &size) override;

private:
    void React(EventDetails *event);

    void SetPage(bool settings);

    void Select(int index);

    // Moves the selection by step rows within the current page, skipping unavailable rows.
    void Navigate(int step);

    void NavigateWithStick(float seconds);

    void RunSelection(int index);

    void RefreshSettings();

    void RefreshMap();

    static std::vector<std::string> AvailableMaps();

    void OpenControls();

    void CloseControls();

    GUI_Interface *m_menu = nullptr;
    std::array<GUI_MenuOption *, 12> m_options{};
    ControlsMenu m_controls;
    sf::Vector2i m_mouse;
    int m_selected = -1;
    int m_pending = -1;
    bool m_settings = false;
    int m_stickDirection = 0;
    float m_stickRepeat = 0.f;
};
