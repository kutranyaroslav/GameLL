#pragma once
#include "GUI_Label.h"

// A regular label with the menu's keyboard selection and disabled appearance.
class GUI_MenuOption : public GUI_Label {
public:
    GUI_MenuOption(const std::string &name, GUI_Interface *owner) : GUI_Label(name, owner) {
        m_type = GUI_ElementType::MenuOption;
    }

    void ReadIn(std::stringstream &input) override;

    void Draw(sf::RenderTarget *target) override;

    void SetSuffix(const std::string &suffix);

    void SetSelected(bool selected);

    void SetAvailable(bool available);

    bool IsAvailable() const { return m_available; }

private:
    sf::String m_caption;
    std::string m_suffix;
    bool m_selected = false;
    bool m_available = true;
};
