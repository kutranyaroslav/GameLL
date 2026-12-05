#pragma once
#include "GUI_Element.h"
#include <cstdint>
#include <fstream>
#include <vector>

// A passive GUI element. DrawOverlay lets the monitor advance independently
// of the interface's cached backdrop and button textures.
class GUI_CameraFeed : public GUI_Element {
public:
    GUI_CameraFeed(const std::string &name, GUI_Interface *owner);

    void ReadIn(std::stringstream &input) override;

    void Update(float seconds) override;

    void DrawOverlay(sf::RenderTarget *target) override;

    void Restart();

    void Draw(sf::RenderTarget *) override {
    }

    void OnClick(const sf::Vector2f &) override {
    }

    void OnRelease() override {
    }

    void OnHover(const sf::Vector2f &) override {
    }

    void OnLeave() override {
    }

    void CallbackSetup() override {
    }

private:
    bool ShowFrame(std::size_t frame);

    std::ifstream m_clip;
    std::vector<std::streamoff> m_offsets;
    std::vector<sf::Uint8> m_bytes;
    sf::Texture m_texture;
    sf::Sprite m_sprite;
    unsigned int m_fps = 0;
    std::size_t m_frame = 0;
    double m_time = 0.0;
};
