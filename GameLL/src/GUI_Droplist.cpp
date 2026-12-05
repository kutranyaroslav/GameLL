#include "GUI_Droplist.h"
#include "GUI_Interface.h"
#include <algorithm>
#include <cmath>

namespace {
    constexpr std::size_t MaxVisibleDroplistOptions = 10;
}

GUI_Droplist::GUI_Droplist(const std::string &i_name, GUI_Interface *i_owner)
    : GUI_Element(i_name, GUI_ElementType::Droplist, i_owner), m_arrow(3) {
    m_isControl = true;
    m_arrow.setFillColor(sf::Color::White);
}

void GUI_Droplist::ReadIn(std::stringstream &i_stream) {
    std::string selected;
    i_stream >> std::ws;
    if (i_stream.peek() != '"') { return; }
    Utils::ReadQuotedString(i_stream, selected);
    if (!selected.empty()) {
        AddOption(selected);
        SetSelectedIndex(0);
    }
}

void GUI_Droplist::OnClick(const sf::Vector2f &i_mousePos) {
    m_optionSelectedOnClick = false;
    const int hoveredOption = m_open ? GetHoveredOption(i_mousePos) : -1;
    if (hoveredOption >= 0) {
        m_optionSelectedOnClick = true;
        SetSelectedIndex(static_cast<std::size_t>(hoveredOption));
        m_open = false;
        m_hoveredIndex = -1;
        SetRedraw(true);
        SetState(GUI_ElementState::Clicked);
        return;
    }
    if (GUI_Element::IsInside(i_mousePos)) {
        m_open = !m_open;
        m_hoveredIndex = m_open ? static_cast<int>(m_selectedIndex) : -1;
        if (m_open && m_selectedIndex >= m_firstVisibleOption + GetVisibleOptionCount()) {
            m_firstVisibleOption = m_selectedIndex - GetVisibleOptionCount() + 1;
        }
        SetState(GUI_ElementState::Clicked);
        SetRedraw(true);
    } else if (m_open) {
        m_open = false;
        m_hoveredIndex = -1;
        SetRedraw(true);
    }
}

void GUI_Droplist::OnRelease() {
    SetState(GUI_ElementState::Neutral);
}

void GUI_Droplist::OnHover(const sf::Vector2f &i_mousePos) {
    SetState(GUI_ElementState::Focused);
    const int hovered = m_open ? GetHoveredOption(i_mousePos) : -1;
    if (hovered != m_hoveredIndex) {
        m_hoveredIndex = hovered;
        SetRedraw(true);
    }
}

void GUI_Droplist::OnLeave() {
    SetState(GUI_ElementState::Neutral);
    if (m_hoveredIndex != -1) {
        m_hoveredIndex = -1;
        SetRedraw(true);
    }
}

void GUI_Droplist::Update(float i_dT) {
}

void GUI_Droplist::Draw(sf::RenderTarget *i_target) {
    i_target->draw(m_visual.m_backgroundSolid);
    if (m_styles[m_state].m_backgroundImage != "")
        i_target->draw(m_visual.m_backgroundImage);
    i_target->draw(m_visual.m_text);

    const sf::Vector2f size = GetSize();
    const float arrowSize = std::max(4.f, std::min(size.y * 0.22f, size.x * 0.12f));
    sf::Color arrowColor = m_styles[m_state].m_textColor;
    if (arrowColor.a == 0) { arrowColor = m_styles[m_state].m_elementColor; }
    if (arrowColor.a == 0) { arrowColor = sf::Color::White; }
    m_arrow.setFillColor(arrowColor);
    m_arrow.setPoint(0, sf::Vector2f(0.f, 0.f));
    m_arrow.setPoint(1, sf::Vector2f(arrowSize, 0.f));
    m_arrow.setPoint(2, sf::Vector2f(arrowSize * 0.5f, arrowSize * 0.6f));
    m_arrow.setPosition(m_position.x + size.x - arrowSize - 8.f * m_scale,
                        m_position.y + (size.y - arrowSize * 0.6f) * 0.5f);
    i_target->draw(m_arrow);
}

void GUI_Droplist::DrawOverlay(sf::RenderTarget *i_target) {
    if (!m_open || m_options.empty()) { return; }
    const sf::FloatRect bounds = GetPopupBounds();
    const float rowHeight = GetPopupRowHeight();
    const GUI_Style &style = m_styles[m_state];
    const sf::Color rowColor = style.m_backgroundColor.a == 0
                                   ? sf::Color(35, 35, 40, 245)
                                   : style.m_backgroundColor;
    const sf::Color hoverColor = style.m_elementColor.a == 0
                                     ? sf::Color(70, 130, 180, 255)
                                     : style.m_elementColor;

    const std::size_t visibleCount = GetVisibleOptionCount();
    for (std::size_t row = 0; row < visibleCount; ++row) {
        const std::size_t index = m_firstVisibleOption + row;
        const float top = bounds.top + static_cast<float>(row) * rowHeight;
        m_optionBackground.setPosition(bounds.left, top);
        m_optionBackground.setSize(sf::Vector2f(bounds.width, rowHeight));
        m_optionBackground.setFillColor(static_cast<int>(index) == m_hoveredIndex
                                            ? hoverColor
                                            : rowColor);
        i_target->draw(m_optionBackground);

        if (const sf::Font *font = m_visual.m_text.getFont()) {
            m_optionText.setFont(*font);
            m_optionText.setCharacterSize(m_visual.m_text.getCharacterSize());
            m_optionText.setFillColor(style.m_textColor);
            m_optionText.setString(m_options[index]);
            m_optionText.setOrigin(0.f, 0.f);
            const sf::FloatRect textBounds = m_optionText.getLocalBounds();
            m_optionText.setPosition(bounds.left + style.m_textPadding.x,
                                     top + (rowHeight - textBounds.height) * 0.5f - textBounds.top);
            i_target->draw(m_optionText);
        }
    }
}

void GUI_Droplist::CallbackSetup() {
}

void GUI_Droplist::ApplyStyle() {
    GUI_Element::ApplyStyle();
    UpdateDisplayedText();
}

bool GUI_Droplist::IsInside(const sf::Vector2f &i_point) {
    return GUI_Element::IsInside(i_point) || (m_open && GetPopupBounds().contains(i_point));
}

void GUI_Droplist::AddOption(const std::string &i_option) {
    m_options.push_back(i_option);
    if (m_options.size() == 1) { m_selectedIndex = 0; }
    UpdateDisplayedText();
    SetRedraw(true);
}

void GUI_Droplist::ClearOptions() {
    m_options.clear();
    m_selectedIndex = 0;
    m_firstVisibleOption = 0;
    m_hoveredIndex = -1;
    m_open = false;
    UpdateDisplayedText();
    SetRedraw(true);
}

bool GUI_Droplist::SetSelectedIndex(std::size_t i_index) {
    if (i_index >= m_options.size()) { return false; }
    if (m_selectedIndex == i_index) { return true; }
    m_selectedIndex = i_index;
    if (m_open) { m_hoveredIndex = static_cast<int>(i_index); }
    if (m_selectedIndex < m_firstVisibleOption) { m_firstVisibleOption = m_selectedIndex; } else if (
        m_selectedIndex >= m_firstVisibleOption + GetVisibleOptionCount()) {
        m_firstVisibleOption = m_selectedIndex - GetVisibleOptionCount() + 1;
    }
    UpdateDisplayedText();
    SetRedraw(true);
    return true;
}

void GUI_Droplist::OnMouseWheel(int i_delta) {
    const std::size_t visible = GetVisibleOptionCount();
    if (!m_open || m_options.size() <= visible || i_delta == 0) { return; }
    const std::size_t maxFirst = m_options.size() - visible;
    if (i_delta > 0) {
        m_firstVisibleOption = (m_firstVisibleOption > 0) ? m_firstVisibleOption - 1 : 0;
    } else {
        m_firstVisibleOption = std::min(maxFirst, m_firstVisibleOption + 1);
    }
    m_hoveredIndex = -1;
    SetRedraw(true);
}

std::size_t GUI_Droplist::GetSelectedIndex() const { return m_selectedIndex; }

const std::string &GUI_Droplist::GetSelectedOption() const {
    static const std::string empty;
    return m_options.empty() ? empty : m_options[m_selectedIndex];
}

const std::vector<std::string> &GUI_Droplist::GetOptions() const { return m_options; }

bool GUI_Droplist::IsOpen() const { return m_open; }
bool GUI_Droplist::WasOptionSelectedOnClick() const { return m_optionSelectedOnClick; }

bool GUI_Droplist::IsPopupInside(const sf::Vector2f &i_point) {
    return m_open && GetPopupBounds().contains(i_point);
}

void GUI_Droplist::Open() {
    if (m_options.empty() || m_open) { return; }
    m_open = true;
    m_hoveredIndex = static_cast<int>(m_selectedIndex);
    if (m_selectedIndex >= m_firstVisibleOption + GetVisibleOptionCount()) {
        m_firstVisibleOption = m_selectedIndex - GetVisibleOptionCount() + 1;
    }
    SetRedraw(true);
}

void GUI_Droplist::Close() {
    if (!m_open) { return; }
    m_open = false;
    m_hoveredIndex = -1;
    SetRedraw(true);
}

void GUI_Droplist::SetColors(const sf::Color &i_background, const sf::Color &i_hover,
                             const sf::Color &i_selected, const sf::Color &i_text) {
    GUI_Style &neutral = m_styles[GUI_ElementState::Neutral];
    GUI_Style &focused = m_styles[GUI_ElementState::Focused];
    GUI_Style &clicked = m_styles[GUI_ElementState::Clicked];
    neutral.m_backgroundColor = i_background;
    neutral.m_elementColor = i_hover;
    focused.m_backgroundColor = i_hover;
    focused.m_elementColor = i_hover;
    clicked.m_backgroundColor = i_selected;
    clicked.m_elementColor = i_selected;
    neutral.m_textColor = focused.m_textColor = clicked.m_textColor = i_text;
    ApplyStyle();
    SetRedraw(true);
}

sf::FloatRect GUI_Droplist::GetPopupBounds() {
    const sf::Vector2f elementPosition = GetGlobalPosition();
    const sf::Vector2f elementSize = GetSize();
    const sf::Vector2f ownerPosition = m_owner ? m_owner->GetGlobalPosition() : sf::Vector2f();
    const sf::Vector2f ownerSize = m_owner ? m_owner->GetSize() : elementSize;
    const float rowHeight = GetPopupRowHeight();
    const float height = rowHeight * static_cast<float>(GetVisibleOptionCount());
    const float width = std::min(elementSize.x, ownerSize.x);
    const float left = std::clamp(elementPosition.x, ownerPosition.x,
                                  ownerPosition.x + std::max(0.f, ownerSize.x - width));
    const float below = elementPosition.y + elementSize.y;
    const float top = below + height <= ownerPosition.y + ownerSize.y
                          ? below
                          : std::max(ownerPosition.y, elementPosition.y - height);
    return sf::FloatRect(left, top, width, height);
}

float GUI_Droplist::GetPopupRowHeight() {
    return std::max(1.f, std::min(GetSize().y,
                                  m_owner ? m_owner->GetSize().y : GetSize().y));
}

std::size_t GUI_Droplist::GetVisibleOptionCount() {
    if (m_options.empty()) { return 0; }
    const float rowHeight = GetPopupRowHeight();
    float available = rowHeight;
    if (m_owner) {
        const sf::Vector2f elementPosition = GetGlobalPosition();
        const sf::Vector2f elementSize = GetSize();
        const sf::Vector2f ownerPosition = m_owner->GetGlobalPosition();
        const sf::Vector2f ownerSize = m_owner->GetSize();
        const float above = std::max(0.f, elementPosition.y - ownerPosition.y);
        const float below = std::max(0.f,
                                     ownerPosition.y + ownerSize.y - (elementPosition.y + elementSize.y));
        available = std::max(above, below);
    }
    const std::size_t fittingRows = static_cast<std::size_t>(std::max(1.f, std::floor(available / rowHeight)));
    return std::min({m_options.size(), MaxVisibleDroplistOptions, fittingRows});
}

void GUI_Droplist::UpdateDisplayedText() {
    m_visual.m_text.setString(GetSelectedOption());
    if (m_owner && m_visual.m_text.getFont()) {
        m_visual.m_text.setOrigin(0.f, 0.f);
        const sf::FloatRect textBounds = m_visual.m_text.getLocalBounds();
        m_visual.m_text.setPosition(m_position.x + m_styles[m_state].m_textPadding.x,
                                    m_position.y + (GetSize().y - textBounds.height) * 0.5f - textBounds.top);
    }
}

int GUI_Droplist::GetHoveredOption(const sf::Vector2f &i_mousePos) {
    if (!m_open || m_options.empty()) { return -1; }
    const sf::FloatRect bounds = GetPopupBounds();
    if (!bounds.contains(i_mousePos)) { return -1; }
    const int row = static_cast<int>((i_mousePos.y - bounds.top) / GetPopupRowHeight());
    const std::size_t visible = GetVisibleOptionCount();
    if (row < 0 || static_cast<std::size_t>(row) >= visible) { return -1; }
    const std::size_t index = m_firstVisibleOption + static_cast<std::size_t>(row);
    return index < m_options.size() ? static_cast<int>(index) : -1;
}
