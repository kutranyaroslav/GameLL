#pragma once
#include "Renderer.h"
namespace model3d {
using Locals = std::vector<TRS>;
vec4 sample(const Track &track, float time);
struct Layer {
    int clip = -1;
    float time = 0, fade = 0, elapsed = 0;
    bool loop = true;
    Locals from, local;
    void play(const Resource &resource, int next, bool repeat, float transition);
    void update(const Resource &resource, float dt);
};
struct Instance : Pose {
    explicit Instance(Asset resource);
    Layer base, upper;
    std::vector<bool> mask;
    int spine = -1;
    float weight = 0, yaw = 0, twist = 0, recoil = 0;
    void setMask(int node);
    void face(sf::Vector2f motion, sf::Vector2f aim, float pitch);
    float speed = 1;
    bool paused = false;
    Locals local;
    void update(float seconds);
    void matrices();
};
} // namespace model3d
