#pragma once

#include "GUI_Element.h"
#include <vector>

// A compact single-selection dropdown. Options are normally populated from code
// with AddOption() after the element is created.
class GUI_Droplist : public GUI_Element {
public:
    GUI_Droplist(const std::string &i_name, GUI_Interface *i_owner);

    void ReadIn(std::stringstream &i_stream) override;

    void OnClick(const sf::Vector2f &i_mousePos) override;

    void OnRelease() override;

    void OnHover(const sf::Vector2f &i_mousePos) override;

    void OnLeave() override;

    void Update(float i_dT) override;

    void Draw(sf::RenderTarget *i_target) override;

    void DrawOverlay(sf::RenderTarget *i_target) override;

    void CallbackSetup() override;

    void ApplyStyle() override;

    bool IsInside(const sf::Vector2f &i_point) override;

    void AddOption(const std::string &i_option);

    void ClearOptions();

    bool SetSelectedIndex(std::size_t i_index);

    void OnMouseWheel(int i_delta);

    std::size_t GetSelectedIndex() const;

    const std::string &GetSelectedOption() const;

    const std::vector<std::string> &GetOptions() const;

    bool IsOpen() const;

    bool WasOptionSelectedOnClick() const;

    bool IsPopupInside(const sf::Vector2f &i_point);

    void Open();

    void Close();

    void SetColors(const sf::Color &i_background, const sf::Color &i_hover,
                   const sf::Color &i_selected, const sf::Color &i_text);

private:
    sf::FloatRect GetPopupBounds();

    float GetPopupRowHeight();

    std::size_t GetVisibleOptionCount();

    void UpdateDisplayedText();

    int GetHoveredOption(const sf::Vector2f &i_mousePos);

    std::vector<std::string> m_options;
    std::size_t m_selectedIndex = 0;
    std::size_t m_firstVisibleOption = 0;
    int m_hoveredIndex = -1;
    bool m_open = false;
    bool m_optionSelectedOnClick = false;
    sf::ConvexShape m_arrow;
    sf::RectangleShape m_optionBackground;
    sf::Text m_optionText;
};
