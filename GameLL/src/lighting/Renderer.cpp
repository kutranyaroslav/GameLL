#include "Lighting.h"
#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include <algorithm>
#include <cmath>
#include <iostream>

namespace Lighting {
bool Renderer::Initialize(const std::string &directory) {
    GAMELL_PROFILE_SCOPE("Shaders / Compile");
    m_shader.reset();
    m_omni.reset();
    m_lastArc = -1.f;
    if (sf::Shader::isAvailable()) {
        auto shader = std::make_unique<sf::Shader>();
        if (shader->loadFromFile(directory + "light.vert", directory + "light.frag")) {
            m_shader = std::move(shader);
            auto omni = std::make_unique<sf::Shader>();
            if (omni->loadFromFile(directory + "light.vert", directory + "light.frag")) {
                omni->setUniform("coneCos", sf::Glsl::Vec2(-2.f, 0.f));
                m_omni = std::move(omni);
            }
            return true;
        }
    }
    std::cerr << "Lighting: GLSL unavailable or light.vert/light.frag failed in "
              << directory << ". Using CPU shading.\n";
    return false;
}

void Renderer::Draw(sf::RenderTarget &target, Pipeline &pipeline, bool forceCPU) {
    GAMELL_PROFILE_SCOPE("Shaders / Lighting Pass");
    GAMELL_PROFILE_GPU("GPU / Lighting Pass");
    sf::RenderStates states(sf::BlendAdd);
    const sf::Shader *previous = nullptr;
    for (const auto &batch : pipeline.Batches()) {
        const auto &v = batch.triangles;
        if (v.empty()) { continue; }
        states.shader = forceCPU ? nullptr : (batch.arc == Tau && m_omni ? m_omni.get() : m_shader.get());
        const float outer = batch.arc == Tau ? -2.f : std::cos(batch.arc * .5f);
        const float inner = std::max(outer + 1.e-6f, std::cos(batch.arc * .2f));
        const auto *data = v.data();
        if (states.shader) {
            GAMELL_PROFILE_COUNT(shaderPasses, 1);
            if (previous != states.shader) {
                GAMELL_PROFILE_COUNT(shaderChanges, 1);
                previous = states.shader;
            }
            if (states.shader == m_shader.get() && batch.arc != m_lastArc) {
                GAMELL_PROFILE_SCOPE("Shaders / Uniform Updates");
                m_shader->setUniform("coneCos", sf::Glsl::Vec2(outer, inner));
                m_lastArc = batch.arc;
            }
        } else {
            // Fixed function interpolation is exact along each radial edge.
            // At the apex use the sector bisector to preserve the cone feather.
            m_fallback = v;
            for (std::size_t i = 0; i < v.size(); ++i) {
                auto p = v[i].texCoords;
                const float r = std::sqrt(p.x * p.x + p.y * p.y);
                float factor = 2 * std::max(0.f, 1 - r) * (v[i].color.a / 255.f);
                if (outer > -1.5f) {
                    if (r < .00001f) {
                        auto j = i - i % 3;
                        p = v[j].texCoords + v[j+1].texCoords + v[j+2].texCoords;
                    }
                    const float cosine = p.x / std::max(.000001f, std::sqrt(p.x * p.x + p.y * p.y));
                    const float edge = std::clamp((cosine - outer) / (inner - outer), 0.f, 1.f);
                    factor *= edge * edge * (3 - 2 * edge);
                }
                // Alpha is interpolated, so two draws preserve highlights without clipping at the apex.
                m_fallback[i].color.a = static_cast<sf::Uint8>(127.5f * factor + .5f);
            }
            data = m_fallback.data();
        }
        GAMELL_PROFILE_SCOPE("Lighting / Draw Calls");
        target.draw(data, v.size(), sf::Triangles, states);
        pipeline.RecordDraw();
        if (!states.shader) {
            target.draw(data, v.size(), sf::Triangles, states);
            pipeline.RecordDraw();
        }
    }
}

void Pipeline::DrawDebug(sf::RenderTarget &target, const Field &field, const std::vector<Light> &lights,
                         Rect view, Overlay mode) const {
    if (mode != Overlay::Geometry && mode != Overlay::Visibility) { return; }
    GAMELL_PROFILE_SCOPE("Lighting / Debug overlay");
    const auto box = [&](Rect r, sf::Color color) {
        sf::RectangleShape shape(r.getSize());
        shape.setPosition(r.getPosition());
        shape.setFillColor(sf::Color::Transparent);
        shape.setOutlineThickness(-1);
        shape.setOutlineColor(color);
        target.draw(shape);
    };
    if (mode == Overlay::Geometry) {
        constexpr float cell = Field::ChunkSize;
        for (float x = std::floor(view.left / cell) * cell; x < view.left + view.width; x += cell) {
            for (float y = std::floor(view.top / cell) * cell; y < view.top + view.height; y += cell) {
                box({x,y,cell,cell}, sf::Color(120,120,255,140));
            }
        }
        for (Cell c : field.Dirty()) { box({c.x*cell, c.y*cell, cell, cell}, sf::Color::Yellow); }
        for (const auto &s : field.Static()) {
            if (view.intersects(s.bounds)) { box(s.bounds, s.transmission ? sf::Color::Blue : sf::Color::Cyan); }
        }
        for (const auto &s : field.Dynamic()) { box(s.bounds, sf::Color::Magenta); }
        for (const auto &light : lights) {
            if (light.radius <= 0 || !std::isfinite(light.radius)) { continue; }
            const auto cached = m_cache.find(light.key);
            const auto color = !Visible(light, view) ? sf::Color::Red :
                cached != m_cache.end() && !cached->second.rebuilt ? sf::Color::Green : sf::Color(255,144,0);
            sf::CircleShape circle(light.radius, 64);
            circle.setPosition(light.Bounds().getPosition());
            circle.setOutlineColor(color);
            circle.setOutlineThickness(-1);
            circle.setFillColor(sf::Color::Transparent);
            target.draw(circle);
            box(light.Bounds(), color);
            box({light.centre.x-2, light.centre.y-2, 4, 4}, color);
        }
    } else {
        for (const auto &batch : m_batches) {
            for (std::size_t i = 0; i < batch.triangles.size(); i += 3) {
                sf::Vertex tri[4];
                for (int j = 0; j < 4; ++j) { tri[j] = sf::Vertex(batch.triangles[i+j%3].position, sf::Color::Yellow); }
                target.draw(tri, 4, sf::LineStrip);
            }
        }
    }
}
}
