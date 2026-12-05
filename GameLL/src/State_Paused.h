#pragma once
#include "StateManager.h"
#include "dev/ErrorLogManager.h"

class State_Paused : public BaseState {
public:
    State_Paused(StateManager *i_stateManager);

    void onCreate() override;

    void onDestroy() override;

    void Activate() override;

    void Deactivate() override;

    void Update(const sf::Time &i_time) override;

    void Draw() override;

    void DrawOverlay() override;

    void Unpause(EventDetails *i_details);

    void ToMainMenu(EventDetails *i_details);

    void OnResize(const sf::Vector2u &i_size) override;

private:
    void Layout(const sf::Vector2u &i_size);

    sf::Text m_text;
    sf::Text m_hint;
    sf::RectangleShape m_rect;
    sf::RectangleShape m_accent;
};
