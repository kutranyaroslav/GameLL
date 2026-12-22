#pragma once
#include "Renderer.h"
namespace model3d {
class SoftwareRasterizer {
public:
    bool draw(sf::RenderTarget &target, sf::Vector2f anchor, const Style &style,
              const std::vector<Draw> &parts, unsigned resolution);
private:
    sf::Texture texture;
    std::vector<sf::Uint8> rgba;
    std::vector<float> depth;
    std::vector<vec3> positions;
    std::vector<mat4> joints;
};
}
