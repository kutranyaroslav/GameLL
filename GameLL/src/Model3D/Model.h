#pragma once
#include <SFML/Graphics/Image.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace model3d {
using namespace glm;
struct TRS {
    vec3 translation{0}, scale{1};
    quat rotation{1, 0, 0, 0};
    mat4 matrix() const {
        return translate(mat4(1), translation) * mat4_cast(rotation) * glm::scale(mat4(1), scale);
    }
};
struct Node {
    std::string name;
    int parent = -1;
    TRS bind;
};
struct Vertex {
    vec3 position{};
    vec2 uv{};
    vec4 joints{}, weights{};
};
struct Material {
    int image = -1;
    vec4 color{1};
    float cutoff = -1;
    bool blend = false, twoSided = false;
};
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned> indices;
    Material material;
};
struct Skin {
    std::vector<int> joints;
    std::vector<mat4> inverseBind;
};
struct Part {
    int node, mesh, skin;
};
enum class Path { Translation, Rotation, Scale };
enum class Mode { Step, Linear, Cubic };
struct Track {
    int node;
    Path path;
    Mode mode;
    std::vector<float> times;
    std::vector<vec4> values;
};
struct Clip {
    std::string name;
    float duration = 0;
    std::vector<Track> tracks;
};
struct Resource {
    std::vector<Node> nodes;
    std::vector<int> order;
    std::vector<Part> parts;
    std::vector<Mesh> meshes;
    std::vector<Skin> skins;
    std::vector<Clip> clips;
    std::vector<sf::Image> images;
    std::vector<std::string> warnings;
    int find(const std::string &name) const;
    int clip(const std::string &name) const;
};
using Asset = std::shared_ptr<const Resource>;
Asset load(const std::string &file);
} // namespace model3d
