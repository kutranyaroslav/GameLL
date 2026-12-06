#include "ControlsMenu.h"
#include "EventManager.h"
#include "FontManager.h"
#include "InputNames.h"
#include "StateManager.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace {
    sf::String Utf8(const char *i_text) {
        return sf::String::fromUtf8(i_text, i_text + std::strlen(i_text));
    }

    constexpr char Title[] = u8"\u0423\u041F\u0420\u0410\u0412\u041B\u0415\u041D\u0418\u0415";
    constexpr char HeaderKeyboard[] = u8"\u041A\u043B\u0430\u0432\u0438\u0430\u0442\u0443\u0440\u0430 \u0438 \u043C\u044B\u0448\u044C";
    constexpr char HeaderPad[] = u8"\u0413\u0435\u0439\u043C\u043F\u0430\u0434";
    constexpr char ResetLabel[] = u8"\u0421\u0431\u0440\u043E\u0441\u0438\u0442\u044C \u043F\u043E \u0443\u043C\u043E\u043B\u0447\u0430\u043D\u0438\u044E";
    constexpr char BackLabel[] = u8"\u041D\u0430\u0437\u0430\u0434";
    constexpr char WaitingKey[] = u8"\u043D\u0430\u0436\u043C\u0438\u0442\u0435 \u043A\u043B\u0430\u0432\u0438\u0448\u0443 \u0438\u043B\u0438 \u043A\u043D\u043E\u043F\u043A\u0443 \u043C\u044B\u0448\u0438\u2026";
    constexpr char WaitingPad[] = u8"\u043D\u0430\u0436\u043C\u0438\u0442\u0435 \u043A\u043D\u043E\u043F\u043A\u0443 \u0433\u0435\u0439\u043C\u043F\u0430\u0434\u0430\u2026";
    constexpr char Footer[] = u8"Enter \u0438\u043B\u0438 \u043A\u043B\u0438\u043A \u2014 \u0438\u0437\u043C\u0435\u043D\u0438\u0442\u044C   \u2190/\u2192 \u2014 \u043A\u043E\u043B\u043E\u043D\u043A\u0430   Esc \u2014 \u043E\u0442\u043C\u0435\u043D\u0430 / \u043D\u0430\u0437\u0430\u0434   \u041A\u0440\u0430\u0441\u043D\u044B\u043C \u2014 \u043A\u043B\u0430\u0432\u0438\u0448\u0430 \u0437\u0430\u043D\u044F\u0442\u0430 \u0434\u0432\u0430\u0436\u0434\u044B";

    void Quad(sf::VertexArray &o_shapes, sf::FloatRect i_rect, sf::Color i_color) {
        const sf::Vector2f a(i_rect.left, i_rect.top), b(i_rect.left + i_rect.width, i_rect.top),
                c(i_rect.left + i_rect.width, i_rect.top + i_rect.height), d(i_rect.left, i_rect.top + i_rect.height);
        for (const sf::Vector2f &p: {a, b, c, a, c, d}) { o_shapes.append(sf::Vertex(p, i_color)); }
    }

    // Layout in the 1920x1080 design space of the UI view.
    constexpr float Left = 160.f, Top = 90.f, RowHeight = 34.f;
    constexpr float KeyColumn = 820.f, PadColumn = 1260.f, Right = 1760.f;
    constexpr float FirstRow = Top + 100.f;
}

const std::vector<ControlsMenu::Action> &ControlsMenu::Actions() {
    static const std::vector<Action> actions = {
        {u8"\u0412\u0432\u0435\u0440\u0445", "Player_Moveup", "Player_StopMoveup", nullptr, nullptr, u8"\u041B\u0435\u0432\u044B\u0439 \u0441\u0442\u0438\u043A"},
        {u8"\u0412\u043D\u0438\u0437", "Player_Movedown", "Player_StopMovedown", nullptr, nullptr, u8"\u041B\u0435\u0432\u044B\u0439 \u0441\u0442\u0438\u043A"},
        {u8"\u0412\u043B\u0435\u0432\u043E", "Player_Moveleft", "Player_StopMoveleft", nullptr, nullptr, u8"\u041B\u0435\u0432\u044B\u0439 \u0441\u0442\u0438\u043A"},
        {u8"\u0412\u043F\u0440\u0430\u0432\u043E", "Player_Moveright", "Player_StopMoveright", nullptr, nullptr, u8"\u041B\u0435\u0432\u044B\u0439 \u0441\u0442\u0438\u043A"},
        {u8"\u041E\u0433\u043E\u043D\u044C / \u0443\u0434\u0430\u0440", "Game_Fire", "Game_FireStop", "Pad_Attack", "Pad_FireStop", nullptr},
        {u8"\u041E\u0433\u043E\u043D\u044C (\u0432\u0442\u043E\u0440\u0430\u044F \u043A\u043B\u0430\u0432\u0438\u0448\u0430)", "Game_FireKey", "Game_FireKeyStop", nullptr, nullptr, nullptr},
        {u8"\u041F\u0440\u0438\u0446\u0435\u043B (\u0443\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0442\u044C)", "Game_AimHold", "Game_AimRelease", "Pad_Aim", nullptr, nullptr},
        {u8"\u041F\u0440\u0438\u0446\u0435\u043B (\u043F\u0435\u0440\u0435\u043A\u043B\u044E\u0447\u0438\u0442\u044C)", "Key_T", nullptr, nullptr, nullptr, nullptr},
        {u8"\u041F\u0435\u0440\u0435\u0437\u0430\u0440\u044F\u0434\u043A\u0430", "Game_Reload", nullptr, "Pad_Reload", nullptr, nullptr},
        {u8"\u0411\u0440\u043E\u0441\u0438\u0442\u044C \u0433\u0440\u0430\u043D\u0430\u0442\u0443", "Game_Throw", nullptr, "Pad_Throw", nullptr, nullptr},
        {u8"\u0421\u043B\u0435\u0434\u0443\u044E\u0449\u0435\u0435 \u043E\u0440\u0443\u0436\u0438\u0435", "Game_NextWeapon", nullptr, "Pad_NextWeapon", nullptr, nullptr},
        {u8"\u041E\u0440\u0443\u0436\u0438\u0435 1", "Game_Weapon1", nullptr, nullptr, nullptr, nullptr},
        {u8"\u041E\u0440\u0443\u0436\u0438\u0435 2", "Game_Weapon2", nullptr, nullptr, nullptr, nullptr},
        {u8"\u041E\u0440\u0443\u0436\u0438\u0435 3", "Game_Weapon3", nullptr, nullptr, nullptr, nullptr},
        {u8"\u0413\u0440\u0430\u043D\u0430\u0442\u0430 (\u043A\u043B\u0430\u0432\u0438\u0448\u0430 4)", "Game_Weapon4", nullptr, nullptr, nullptr, nullptr},
        {u8"\u041F\u0440\u0438\u0441\u0435\u0441\u0442\u044C", "Key_LeftControl", nullptr, "Pad_Crouch", nullptr, nullptr},
        {u8"\u0412\u0437\u0430\u0438\u043C\u043E\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435", "Key_E", nullptr, "Pad_Interact", nullptr, nullptr},
        {u8"\u0424\u043E\u043D\u0430\u0440\u0438\u043A", "Game_Flashlight", nullptr, "Pad_Flashlight", nullptr, nullptr},
        {u8"\u041F\u0430\u0443\u0437\u0430", "Key_P", nullptr, "Pad_Pause", nullptr, nullptr},
        {u8"\u0422\u0435\u0441\u0442\u043E\u0432\u044B\u0439 \u043D\u0430\u0431\u043E\u0440 (\u043E\u0440\u0443\u0436\u0438\u0435, \u043F\u0430\u0442\u0440\u043E\u043D\u044B, \u0433\u0440\u0430\u043D\u0430\u0442\u044B)", "Game_TestKit", nullptr, nullptr, nullptr, nullptr},
        {u8"\u041F\u043E\u0434\u0441\u043A\u0430\u0437\u043A\u0430 \u043F\u043E \u0443\u043F\u0440\u0430\u0432\u043B\u0435\u043D\u0438\u044E", "Game_Controls", nullptr, nullptr, nullptr, nullptr},
    };
    return actions;
}

std::vector<std::string> ControlsMenu::BindingNames() {
    std::vector<std::string> names;
    for (const Action &action: Actions()) {
        for (const char *name: {action.m_key, action.m_keyRelease, action.m_pad, action.m_padRelease}) {
            if (name) { names.emplace_back(name); }
        }
    }
    return names;
}

ControlsMenu::ControlsMenu(SharedContext *i_context) : m_context(i_context),
                                                       m_events(i_context ? i_context->m_eventManager : nullptr) {
}

void ControlsMenu::Open() {
    m_open = true;
    m_wantsClose = false;
    m_waiting = false;
    m_row = 0;
    m_column = 0;
    if (!m_font && m_context && m_context->m_fontManager && m_context->m_fontManager->RequireResource("Main")) {
        m_font = m_context->m_fontManager->GetResource("Main");
        m_text.setFont(*m_font);
    }
}

void ControlsMenu::Close() {
    if (m_events) { m_events->CancelCapture(); }
    m_open = false;
    m_waiting = false;
    m_wantsClose = false;
}

void ControlsMenu::OnKey(const std::string &i_binding) {
    if (!m_open || m_waiting) { return; }
    if (i_binding == "Key_Up") {
        m_row = (m_row + RowCount() - 1) % RowCount();
    } else if (i_binding == "Key_Down") {
        m_row = (m_row + 1) % RowCount();
    } else if (i_binding == "Key_Left" || i_binding == "Key_Right") {
        m_column = 1 - m_column;
    } else if (i_binding == "MainMenu_Accept" || i_binding == "Pad_Accept") {
        Activate();
    } else if (i_binding == "Key_Escape" || i_binding == "Pad_Back") {
        m_wantsClose = true;
    }
}

void ControlsMenu::OnMouseMove(sf::Vector2f i_uiPoint) {
    if (!m_open || m_waiting) { return; }
    int row, column;
    if (HitTest(i_uiPoint, row, column)) {
        m_row = row;
        if (column >= 0) { m_column = column; }
    }
}

void ControlsMenu::OnClick(sf::Vector2f i_uiPoint) {
    if (!m_open || m_waiting) { return; }
    int row, column;
    if (!HitTest(i_uiPoint, row, column)) { return; }
    m_row = row;
    if (column >= 0) { m_column = column; }
    Activate();
}

bool ControlsMenu::HitTest(sf::Vector2f i_uiPoint, int &o_row, int &o_column) const {
    if (i_uiPoint.x < Left - 30.f || i_uiPoint.x > Right || i_uiPoint.y < FirstRow) { return false; }
    const int row = static_cast<int>((i_uiPoint.y - FirstRow) / RowHeight);
    const int actions = static_cast<int>(Actions().size());
    // Reset and Back sit half a row below the actions.
    if (row < actions) {
        o_row = row;
    } else {
        const float below = i_uiPoint.y - (FirstRow + RowHeight * (actions + 0.5f));
        if (below < 0.f) { return false; }
        const int extra = static_cast<int>(below / RowHeight);
        if (extra > 1) { return false; }
        o_row = actions + extra;
    }
    o_column = i_uiPoint.x >= PadColumn - 20.f ? 1 : (i_uiPoint.x >= KeyColumn - 20.f ? 0 : -1);
    return true;
}

void ControlsMenu::Activate() {
    if (m_row == BackRow()) {
        m_wantsClose = true;
    } else if (m_row == ResetRow()) {
        if (m_events) { m_events->ResetBindings(BindingNames()); }
    } else {
        const Action &action = Actions()[m_row];
        if (m_column == 1 && !action.m_pad) { return; }
        StartWaiting();
    }
}

void ControlsMenu::StartWaiting() {
    if (!m_events) { return; }
    m_waiting = true;
    m_blink.restart();
    m_events->BeginCapture([this](const sf::Event &i_event) {
        if (i_event.type == sf::Event::KeyPressed && i_event.key.code == sf::Keyboard::Escape) {
            m_waiting = false;           // cancel, keep the old input
            return true;
        }
        if (!Assign(i_event)) { return false; }
        m_waiting = false;
        m_events->SaveUserBindings(BindingNames());
        return true;
    });
}

bool ControlsMenu::Assign(const sf::Event &i_event) {
    if (!m_events || m_row < 0 || m_row >= static_cast<int>(Actions().size())) { return false; }
    const Action &action = Actions()[m_row];
    EventType press, release;
    int code;
    if (m_column == 0) {
        if (i_event.type == sf::Event::KeyPressed && i_event.key.code != sf::Keyboard::Unknown) {
            press = EventType::KeyDown;
            release = EventType::KeyUp;
            code = static_cast<int>(i_event.key.code);
        } else if (i_event.type == sf::Event::MouseButtonPressed) {
            press = EventType::MButtonDown;
            release = EventType::MButtonUp;
            code = static_cast<int>(i_event.mouseButton.button);
        } else {
            return false;
        }
        m_events->SetBindingEvents(action.m_key, {{press, EventInfo(code)}});
        if (action.m_keyRelease) { m_events->SetBindingEvents(action.m_keyRelease, {{release, EventInfo(code)}}); }
        return true;
    }
    if (!action.m_pad || i_event.type != sf::Event::JoystickButtonPressed) { return false; }
    code = static_cast<int>(i_event.joystickButton.button);
    m_events->SetBindingEvents(action.m_pad, {{EventType::JButtonDown, EventInfo(code)}});
    if (action.m_padRelease) {
        m_events->SetBindingEvents(action.m_padRelease, {{EventType::JButtonUp, EventInfo(code)}});
    }
    return true;
}

std::string ControlsMenu::KeyText(const char *i_binding) const {
    if (!i_binding || !m_events) { return ""; }
    const Binding *binding = m_events->FindBinding(i_binding);
    if (!binding || binding->m_events.empty()) { return "-"; }
    const auto &event = binding->m_events.front();
    return InputNames::DisplayName(InputNames::DeviceOfEvent(static_cast<int>(event.first)), event.second.m_code);
}

bool ControlsMenu::IsDuplicate(const char *i_binding) const {
    if (!i_binding || !m_events) { return false; }
    const Binding *mine = m_events->FindBinding(i_binding);
    if (!mine || mine->m_events.empty()) { return false; }
    const auto key = std::make_pair(mine->m_events.front().first, mine->m_events.front().second.m_code);
    int uses = 0;
    for (const Action &action: Actions()) {
        for (const char *name: {action.m_key, action.m_pad}) {
            const Binding *other = name ? m_events->FindBinding(name) : nullptr;
            if (other && !other->m_events.empty() &&
                std::make_pair(other->m_events.front().first, other->m_events.front().second.m_code) == key) {
                ++uses;
            }
        }
    }
    return uses > 1;
}

void ControlsMenu::Draw(sf::RenderWindow &i_window, const sf::View &i_uiView) {
    if (!m_open || !m_font) { return; }
    const sf::View previous = i_window.getView();
    // Fit the 1920x1080 layout into the UI view, whatever the window size.
    const sf::Vector2f viewSize = i_uiView.getSize();
    const float scale = std::min(viewSize.x / 1920.f, viewSize.y / 1080.f);
    const sf::Vector2f offset = i_uiView.getCenter() - viewSize * 0.5f +
                                (viewSize - sf::Vector2f(1920.f, 1080.f) * scale) * 0.5f;
    i_window.setView(i_uiView);
    const auto at = [&](float x, float y) { return offset + sf::Vector2f(x, y) * scale; };

    const sf::Color text(228, 221, 201), dim(170, 166, 150), accent(193, 78, 45), warn(230, 70, 60);
    m_shapes.clear();
    // An opaque backdrop over the whole menu, with the accent bar beside the list.
    const sf::Vector2f corner = at(0.f, 0.f);
    Quad(m_shapes, {corner.x - 4.f, corner.y - 4.f, 1928.f * scale, 1088.f * scale}, sf::Color(6, 9, 12, 246));
    Quad(m_shapes, {at(Left - 60.f, 0).x, at(0, Top - 30.f).y, 6.f * scale, (RowHeight * (RowCount() + 1) + 190.f) * scale},
         accent);
    const auto rowY = [&](int row) {
        const int actions = static_cast<int>(Actions().size());
        return FirstRow + RowHeight * (row < actions ? row : row + 0.5f);
    };
    // Selected row and cell.
    const float selY = rowY(m_row);
    Quad(m_shapes, {at(Left - 30.f, selY).x, at(0, selY).y, (Right - Left + 30.f) * scale, RowHeight * scale},
         sf::Color(255, 255, 255, 18));
    if (m_row < static_cast<int>(Actions().size())) {
        const float cellX = m_column == 0 ? KeyColumn : PadColumn;
        Quad(m_shapes, {at(cellX - 20.f, selY).x, at(0, selY).y, 4.f * scale, RowHeight * scale}, accent);
    } else {
        Quad(m_shapes, {at(Left - 30.f, selY).x, at(0, selY).y, 4.f * scale, RowHeight * scale}, accent);
    }
    i_window.draw(m_shapes);

    const auto put = [&](const sf::String &i_string, float x, float y, unsigned int i_size, sf::Color i_color) {
        m_text.setString(i_string);
        m_text.setCharacterSize(static_cast<unsigned int>(std::max(8.f, i_size * scale)));
        m_text.setFillColor(i_color);
        m_text.setPosition(at(x, y + 6.f));
        i_window.draw(m_text);
    };
    put(Utf8(Title), Left, Top - 30.f, 40, text);
    put(Utf8(HeaderKeyboard), KeyColumn, Top + 55.f, 22, dim);
    put(Utf8(HeaderPad), PadColumn, Top + 55.f, 22, dim);
    const bool blinkOn = std::fmod(m_blink.getElapsedTime().asSeconds(), 1.f) < 0.65f;
    for (int row = 0; row < static_cast<int>(Actions().size()); ++row) {
        const Action &action = Actions()[row];
        const float y = rowY(row);
        put(Utf8(action.m_label), Left, y, 24, text);
        const bool waitingHere = m_waiting && row == m_row;
        if (waitingHere && m_column == 0) {
            if (blinkOn) { put(Utf8(WaitingKey), KeyColumn, y, 22, accent); }
        } else {
            put(KeyText(action.m_key), KeyColumn, y, 26, IsDuplicate(action.m_key) ? warn : text);
        }
        if (waitingHere && m_column == 1) {
            if (blinkOn) { put(Utf8(WaitingPad), PadColumn, y, 22, accent); }
        } else if (action.m_pad) {
            put(KeyText(action.m_pad), PadColumn, y, 26, IsDuplicate(action.m_pad) ? warn : dim);
        } else if (action.m_padNote) {
            put(Utf8(action.m_padNote), PadColumn, y, 22, dim);
        }
    }
    put(Utf8(ResetLabel), Left, rowY(ResetRow()), 26, text);
    put(Utf8(BackLabel), Left, rowY(BackRow()), 26, text);
    put(Utf8(Footer), Left, rowY(BackRow()) + RowHeight * 1.4f, 18, dim);
    i_window.setView(previous);
}
