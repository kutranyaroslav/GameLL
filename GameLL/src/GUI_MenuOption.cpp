#include "GUI_MenuOption.h"

void GUI_MenuOption::ReadIn(std::stringstream &input) {
    std::string utf8;
    Utils::ReadQuotedString(input, utf8);
    m_caption = sf::String::fromUtf8(utf8.begin(), utf8.end());
    m_visual.m_text.setString(m_caption);
}

void GUI_MenuOption::SetSuffix(const std::string &suffix) {
    if (suffix == m_suffix) { return; }
    m_suffix = suffix;
    // UTF-8, like the captions read from the interface file.
    m_visual.m_text.setString(m_caption + sf::String::fromUtf8(suffix.begin(), suffix.end()));
    SetRedraw(true);
}

void GUI_MenuOption::SetSelected(bool selected) {
    if (m_selected == selected) { return; }
    m_selected = selected;
    SetRedraw(true);
}

void GUI_MenuOption::SetAvailable(bool available) {
    if (m_available == available) { return; }
    m_available = available;
    SetRedraw(true);
}

void GUI_MenuOption::Draw(sf::RenderTarget *target) {
    if (m_available && m_selected) {
        const auto pos = GetPosition();
        const auto size = GetSize();
        const auto accent = m_styles[GUI_ElementState::Focused].m_elementColor;
        const auto tint = m_styles[GUI_ElementState::Focused].m_backgroundColor;
        const sf::Color fade(tint.r, tint.g, tint.b, 0);
        const sf::Vertex wash[] = {
            {pos, tint}, {{pos.x + size.x, pos.y}, fade},
            {pos + size, fade}, {{pos.x, pos.y + size.y}, tint}
        };
        target->draw(wash, 4, sf::Quads);
        sf::RectangleShape bar({5.f * m_scale, size.y});
        bar.setPosition(pos);
        bar.setFillColor(accent);
        target->draw(bar);
    }
    m_visual.m_text.setFillColor(m_available ? m_styles[m_state].m_textColor : sf::Color(90, 98, 96));
    target->draw(m_visual.m_text);
}
