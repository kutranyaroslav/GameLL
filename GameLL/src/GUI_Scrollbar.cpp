#include "GUI_Scrollbar.h"
#include <algorithm>
#include <sstream>

GUI_Scrollbar::GUI_Scrollbar(const std::string &i_name, GUI_Interface *i_owner) : GUI_Element(
    i_name, GUI_ElementType::Scrollbar, i_owner) {
    m_isControl = true;
    debugText.setPosition(1400, 10);
    // GetResource returns null for a font that was never loaded.
    if (i_owner && i_owner->GetGuiManager() && i_owner->GetGuiManager()->GetSharedContext()->m_fontManager) {
        sf::Font *font = i_owner->GetGuiManager()->GetSharedContext()->m_fontManager->GetResource("Main");
        if (font) { debugText.setFont(*font); }
    }
}

GUI_Scrollbar::~GUI_Scrollbar() {
}

void GUI_Scrollbar::ReadIn(std::stringstream &i_stream) {
    std::string type;
    i_stream >> type;
    if (type == "Horizontal") {
        m_sliderType = SliderType::Horizontal;
        m_slider.setPosition(0, GetPosition().y);
    } else {
        m_sliderType = SliderType::Vertical;
        m_slider.setPosition(GetPosition().x, 0);
    }
}

void GUI_Scrollbar::OnClick(const sf::Vector2f &i_mousePos) {
    if (!m_owner) { return; }
    // The scrollbar is rendered into the interface's control texture, where its
    // shapes use interface-local coordinates. Convert the pointer to that same
    // space before testing the handle (and allow clicking the track to page).
    const sf::Vector2f local = i_mousePos - m_owner->GetGlobalPosition();
    const bool horizontal = m_sliderType == SliderType::Horizontal;
    const sf::FloatRect handle = m_slider.getGlobalBounds();
    const sf::FloatRect track = m_visual.m_backgroundSolid.getGlobalBounds();
    if (!track.contains(local)) { return; }
    SetState(GUI_ElementState::Clicked);
    m_mouseMoveLast = i_mousePos;
    if (!handle.contains(local) && m_workArea > 0.f) {
        const float clickAxis = horizontal ? local.x : local.y;
        const float trackStart = horizontal ? track.left : track.top;
        const float handleLength = horizontal ? handle.width : handle.height;
        const float next = std::clamp(clickAxis - trackStart - handleLength * 0.5f,
                                      0.f, m_workArea);
        if (horizontal) { m_slider.setPosition(next, m_slider.getPosition().y); } else {
            m_slider.setPosition(m_slider.getPosition().x, next);
        }
        const float percentage = (next / m_workArea) * 100.f;
        if (horizontal) { m_owner->UpdateScrollHorizontal(percentage); } else {
            m_owner->UpdateScrollVertical(percentage);
        }
        SetRedraw(true);
    }
}

void GUI_Scrollbar::OnRelease() {
    SetState(GUI_ElementState::Neutral);
}

void GUI_Scrollbar::OnHover(const sf::Vector2f &i_mousePos) {
    if (GetState() != GUI_ElementState::Clicked) { SetState(GUI_ElementState::Focused); }
}

void GUI_Scrollbar::OnLeave() {
    if (GetState() != GUI_ElementState::Clicked) { SetState(GUI_ElementState::Neutral); }
}

void GUI_Scrollbar::UpdateStyle(const GUI_ElementState &i_state, const GUI_Style &i_style) {
    GUI_Element::UpdateStyle(i_state, i_style);
    if (m_sliderType == SliderType::Horizontal) {
        m_styles[m_state].m_size.x = m_owner->GetSize().x;
    } else {
        m_styles[m_state].m_size.y = m_owner->GetSize().y;
    }
}

void GUI_Scrollbar::Update(float i_dT) {
    bool horizontal = m_sliderType == SliderType::Horizontal;
    if (GetState() != GUI_ElementState::Clicked) {
        return;
    }
    SharedContext *context = m_owner->GetGuiManager()->GetSharedContext();
    if (!context || !context->m_eventManager || !context->m_wind) { return; }
    auto *window = context->m_wind->GetRenderWindow();
    const sf::Vector2f mousepos = window->mapPixelToCoords(
        context->m_eventManager->GetMousePos(window), *context->m_wind->GetUIView());
    if (m_mouseMoveLast == mousepos) { return; }
    sf::Vector2f difference = mousepos - m_mouseMoveLast;
    m_mouseMoveLast = mousepos;
    m_slider.move((horizontal ? sf::Vector2f(difference.x, 0.f) : sf::Vector2f(0.f, difference.y)));
    // Clamp the handle to its track along this bar's own axis. m_workArea is the
    // travel ApplyStyle worked out, so the track end needs no separate check and
    // there is no need to consult the perpendicular bar.
    sf::Vector2f handlePos = m_slider.getPosition();
    if (horizontal) {
        if (handlePos.x < 0.f) { handlePos.x = 0.f; }
        if (handlePos.x > m_workArea) { handlePos.x = m_workArea; }
    } else {
        if (handlePos.y < 0.f) { handlePos.y = 0.f; }
        if (handlePos.y > m_workArea) { handlePos.y = m_workArea; }
    }
    m_slider.setPosition(handlePos);
    if (m_workArea <= 0.f) {
        SetRedraw(true);
        return;
    }
    const float travel = (horizontal ? handlePos.x : handlePos.y);
    const float percentage = (travel / m_workArea) * 100.f;
    if (horizontal) { m_owner->UpdateScrollHorizontal(percentage); } else { m_owner->UpdateScrollVertical(percentage); }
    SetRedraw(true);
}

void GUI_Scrollbar::Draw(sf::RenderTarget *i_target) {
    i_target->draw(debugText);
    i_target->draw(m_visual.m_backgroundSolid);
    i_target->draw(m_slider);
}

void GUI_Scrollbar::DrawOverlay(sf::RenderTarget *i_target) {
}

void GUI_Scrollbar::ApplyStyle() {
    GUI_Element::ApplyStyle();

    const bool horizontal =
            m_sliderType == SliderType::Horizontal;

    auto &bgSolid = m_visual.m_backgroundSolid;
    const sf::Vector2f ownerSize = m_owner->GetSize();

    const float thickness = horizontal
                                ? m_styles[m_state].m_size.y
                                : m_styles[m_state].m_size.x;

    GUI_Element *crossBar = m_owner->GetElement(
        horizontal
            ? "ScrollbarVertical"
            : "ScrollbarHorizontal"
    );

    float crossThickness = 0.f;

    if (crossBar) {
        crossThickness = horizontal
                             ? crossBar->GetSize().x
                             : crossBar->GetSize().y;
    }

    float length = (horizontal ? ownerSize.x : ownerSize.y)
                   - crossThickness;

    length = std::max(0.f, length);

    const sf::Vector2f barSize = horizontal
                                     ? sf::Vector2f(length, thickness)
                                     : sf::Vector2f(thickness, length);

    bgSolid.setSize(barSize);
    bgSolid.setFillColor(sf::Color(35, 35, 40));

    SetSize(barSize);

    SetPosition(horizontal
                    ? sf::Vector2f(0.f, ownerSize.y - barSize.y)
                    : sf::Vector2f(ownerSize.x - barSize.x, 0.f));

    bgSolid.setPosition(GetPosition());

    const float content = horizontal
                              ? m_owner->GetContentSize().x
                              : m_owner->GetContentSize().y;

    const sf::Vector2f viewport = m_owner->GetContentViewportSize();
    const float visible = horizontal ? viewport.x : viewport.y;

    float fraction = 1.f;

    if (content > visible && content > 0.f)
        fraction = visible / content;

    const float minHandle = horizontal
                                ? m_styles[m_state].m_elementSize.x
                                : m_styles[m_state].m_elementSize.y;

    float handleLength = std::min(length * fraction, length);
    handleLength = std::max(0.f, handleLength);

    if (handleLength > 0.f)
        handleLength = std::max(
            handleLength,
            std::min(minHandle, length)
        );

    m_workArea = std::max(0.f, length - handleLength);

    m_slider.setSize(horizontal
                         ? sf::Vector2f(handleLength, barSize.y)
                         : sf::Vector2f(barSize.x, handleLength));

    m_slider.setFillColor(sf::Color(220, 50, 50));

    const int scroll = horizontal ? m_owner->GetScrollHorizontal() : m_owner->GetScrollVertical();
    const float offset = content > visible
                             ? m_workArea * std::clamp(scroll / (content - visible), 0.f, 1.f)
                             : 0.f;
    m_slider.setPosition(GetPosition() + (horizontal
                                              ? sf::Vector2f(offset, 0.f)
                                              : sf::Vector2f(0.f, offset)));
}

void GUI_Scrollbar::SetPosition(const sf::Vector2f &i_pos) {
    GUI_Element::SetPosition(i_pos);
    if (m_sliderType == SliderType::Horizontal) { m_position.x = 0; } else { m_position.y = 0; }
}

void GUI_Scrollbar::CallbackSetup() {
}
