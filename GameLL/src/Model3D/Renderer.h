#pragma once
#include "Model.h"
#include <SFML/Graphics.hpp>
namespace model3d {
struct Style {
    unsigned resolution = 128;
    float scale = 32, pitch = 32, rotation = 0, ambient = 1;
    bool smooth = false, dither = false;
    sf::Vector2f offset{};
    sf::Vector2f project(vec3 p) const;
    sf::FloatRect bounds(sf::Vector2f anchor) const;
};
struct Pose {
    Asset asset;
    std::vector<mat4> global;
    explicit Pose(Asset source);
};
struct Draw {
    const Pose &pose;
    mat4 root{1};
};
class Renderer {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    Renderer();
    ~Renderer();
    size_t calls = 0;
    std::string device, shaderStatus = "not attempted", framebuffer = "not attempted";
    const std::string &lastError() const { return error; }
private:
    std::string error;
    bool drawGL(sf::RenderTarget &target, sf::Vector2f anchor, const Style &style,
                const std::vector<Draw> &draws);
    class Software;
    std::unique_ptr<Software> software;
public:
    bool usedSoftware() const { return softwareDrawn; }
private:
    bool softwareDrawn = false;
public:
    bool draw(sf::RenderTarget &target, sf::Vector2f anchor, const Style &style,
              const std::vector<Draw> &draws);
};
} // namespace model3d
