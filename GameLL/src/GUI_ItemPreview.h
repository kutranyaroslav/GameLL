#pragma once
#include "GUI_Label.h"

// A clipped image viewer owned and drawn by GUI_Interface like any other element.
class GUI_ItemPreview : public GUI_Label {
public:
    GUI_ItemPreview(const std::string &name, GUI_Interface *owner);

    ~GUI_ItemPreview() override;

    bool SetImage(const std::string &texture);

    bool HasImage() const { return !m_texture.empty(); }

    void Rotate(float degrees);

    void Zoom(float amount);

    void ResetView();

    void Draw(sf::RenderTarget *target) override;

private:
    std::string m_texture;
    float m_angle = 0.f;
    float m_zoom = 1.f;
    sf::RenderTexture m_surface;
};
