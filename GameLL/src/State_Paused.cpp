#include "State_Paused.h"
#include "dev/ErrorLogManager.h"
#include <iterator>

namespace {
    // Written as \u escapes so every compiler reads them the same, whatever the source encoding.
    constexpr char Title[] = u8"\u041F\u0410\u0423\u0417\u0410";
    constexpr char Hint[] = u8"P \u0438\u043B\u0438 Start \u2014 \u043F\u0440\u043E\u0434\u043E\u043B\u0436\u0438\u0442\u044C     Esc \u0438\u043B\u0438 B \u2014 \u0433\u043B\u0430\u0432\u043D\u043E\u0435 \u043C\u0435\u043D\u044E";
}

State_Paused::State_Paused(StateManager *i_stateManager) : BaseState(i_stateManager) {
}

void State_Paused::onCreate() {
    m_state = StateType::Paused;
    SetTransparent(true);
    // The overlay is screen space, so it uses the UI view rather than the
    // game view State_Game leaves on the target.
    m_view = m_stateManager->GetSharedContext()->m_wind->GetUIView();
    FontManager *fonts = m_stateManager->GetSharedContext()->m_fontManager;
    if (fonts && fonts->RequireResource("Main")) {
        m_text.setFont(*fonts->GetResource("Main"));
        m_hint.setFont(*fonts->GetResource("Main"));
    }
    // Same palette as the main menu (MainMenuLabel.style).
    m_text.setString(sf::String::fromUtf8(std::begin(Title), std::end(Title) - 1));
    m_text.setFillColor(sf::Color(228, 221, 201));
    m_hint.setString(sf::String::fromUtf8(std::begin(Hint), std::end(Hint) - 1));
    m_hint.setFillColor(sf::Color(199, 194, 177));
    m_rect.setFillColor(sf::Color(6, 10, 14, 190));
    m_accent.setFillColor(sf::Color(193, 78, 45));
    Layout(m_stateManager->GetSharedContext()->m_wind->GetWindowSize());

    EventManager *evMgr = m_stateManager->GetSharedContext()->m_eventManager;
    evMgr->AddCallback(StateType::Paused, "Key_P", &State_Paused::Unpause, this);
    evMgr->AddCallback(StateType::Paused, "Pad_Pause", &State_Paused::Unpause, this);
    evMgr->AddCallback(StateType::Paused, "Key_Escape", &State_Paused::ToMainMenu, this);
    evMgr->AddCallback(StateType::Paused, "Pad_Back", &State_Paused::ToMainMenu, this);
}

// Sizes follow the window height, like the 1920x1080 GUI layouts.
void State_Paused::Layout(const sf::Vector2u &i_size) {
    if (!i_size.x || !i_size.y) { return; }
    const float scale = static_cast<float>(i_size.y) / 1080.f;
    const sf::Vector2f centre(i_size.x / 2.f, i_size.y / 2.f);
    m_rect.setSize(sf::Vector2f(i_size));
    m_rect.setPosition(0.f, 0.f);

    m_text.setCharacterSize(static_cast<unsigned int>(64 * scale));
    m_hint.setCharacterSize(static_cast<unsigned int>(26 * scale));
    const sf::FloatRect title = m_text.getLocalBounds();
    m_text.setOrigin(title.left + title.width / 2.f, title.top + title.height / 2.f);
    m_text.setPosition(centre.x, centre.y - 30.f * scale);
    const sf::FloatRect hint = m_hint.getLocalBounds();
    m_hint.setOrigin(hint.left + hint.width / 2.f, hint.top);
    m_hint.setPosition(centre.x, centre.y + 40.f * scale);

    m_accent.setSize(sf::Vector2f(6.f * scale, title.height + 20.f * scale));
    m_accent.setOrigin(0.f, m_accent.getSize().y / 2.f);
    m_accent.setPosition(centre.x - title.width / 2.f - 28.f * scale, m_text.getPosition().y);
}

void State_Paused::OnResize(const sf::Vector2u &i_size) {
    Layout(i_size);
}

void State_Paused::ToMainMenu(EventDetails *) {
    m_stateManager->SwitchTo(StateType::MainMenu);
}

void State_Paused::onDestroy() {
    EventManager *evMgr = m_stateManager->GetSharedContext()->m_eventManager;
    evMgr->RemoveCallback(StateType::Paused, "Key_P");
    evMgr->RemoveCallback(StateType::Paused, "Pad_Pause");
    evMgr->RemoveCallback(StateType::Paused, "Key_Escape");
    evMgr->RemoveCallback(StateType::Paused, "Pad_Back");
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
    window->draw(m_accent);
    window->draw(m_text);
    window->draw(m_hint);
}

void State_Paused::Unpause(EventDetails *i_details) {
    m_stateManager->SwitchTo(StateType::Game);
}

void State_Paused::Activate() {
    Layout(m_stateManager->GetSharedContext()->m_wind->GetWindowSize());
}

void State_Paused::Deactivate() {
}

void State_Paused::Update(const sf::Time &i_Time) {
}
