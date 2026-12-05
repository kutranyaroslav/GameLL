#include "State_Paused.h"
#include "dev/ErrorLogManager.h"

State_Paused::State_Paused(StateManager *i_stateManager) : BaseState(i_stateManager) {
}

void State_Paused::onCreate() {
    m_state = StateType::Paused;
    SetTransparent(true);
    // The overlay is screen space, so it uses the UI view rather than the
    // game view State_Game leaves on the target.
    m_view = m_stateManager->GetSharedContext()->m_wind->GetUIView();
    // This font used to be loaded from an absolute path on one developer
    // machine, so everywhere else m_text ended up with no usable font.
    FontManager *fonts = m_stateManager->GetSharedContext()->m_fontManager;
    m_text.setCharacterSize(30);
    if (fonts && fonts->RequireResource("Main")) {
        m_text.setFont(*fonts->GetResource("Main"));
    }
    m_text.setString(sf::String("PAUSED"));
    m_text.setStyle(sf::Text::Bold);
    sf::Vector2u windowSize = m_stateManager->GetSharedContext()->m_wind->GetWindowSize();
    sf::FloatRect textRect = m_text.getGlobalBounds();
    m_text.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
    m_text.setPosition(windowSize.x / 2.0f, windowSize.y / 2.0f);
    m_rect.setSize(sf::Vector2f(windowSize));
    m_rect.setPosition(0, 0);
    m_rect.setFillColor(sf::Color(0, 0, 0, 150));
    EventManager *evMgr = m_stateManager->GetSharedContext()->m_eventManager;
    evMgr->AddCallback(StateType::Paused, "Key_P", &State_Paused::Unpause, this);
    evMgr->AddCallback(StateType::Paused, "Pad_Pause", &State_Paused::Unpause, this);
    try {
        m_stateManager->GetCurrentState();
    } catch (const cException &e) {
        THROW_EXCEPTION(1, "read on null ");
        m_stateManager->GetSharedContext()->m_errorLogManager->createFile("devlog.txt");
        m_stateManager->GetSharedContext()->m_errorLogManager->LogException(e);
    }
}

void State_Paused::onDestroy() {
    EventManager *evMgr = m_stateManager->GetSharedContext()->m_eventManager;
    evMgr->RemoveCallback(StateType::Paused, "Key_P");
    evMgr->RemoveCallback(StateType::Paused, "Pad_Pause");
    FontManager *fonts = m_stateManager->GetSharedContext()->m_fontManager;
    if (fonts) { fonts->ReleaseResource("Main"); }
}

// Nothing of the pause screen belongs to the scene: the world underneath is
// drawn by State_Game.
void State_Paused::Draw() {
}

// The dim and the label are screen space furniture, so they go on after the
// scene has been post processed. Inside it the lighting multiply would have
// darkened the label wherever the player happened to be standing, and the
// grain would have crawled over both.
void State_Paused::DrawOverlay() {
    Window *wind = m_stateManager->GetSharedContext()->m_wind;
    sf::RenderWindow *window = wind->GetRenderWindow();
    window->setView(*wind->GetUIView());
    window->draw(m_rect);
    window->draw(m_text);
}

void State_Paused::Unpause(EventDetails *i_details) {
    m_stateManager->SwitchTo(StateType::Game);
}

void State_Paused::Activate() {
}

void State_Paused::Deactivate() {
}

void State_Paused::Update(const sf::Time &i_Time) {
}
