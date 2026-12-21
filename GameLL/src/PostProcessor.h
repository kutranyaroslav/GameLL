#pragma once
#include "SFML/Graphics.hpp"
#include "ShaderManager.h"
#include <memory>

class PostProcessor {
public:
    void LoadShaders(ShaderManager *i_shaderMgr);

    void OnResize(unsigned int i_w, unsigned int i_h);

    void ApplyBloom(sf::RenderTexture &i_sceneRT, float i_threshold, float i_intensity);

private:
    bool m_ready = false;
    float m_threshold = -1.f;
    sf::RenderTexture m_brightPass, m_blurH, m_blurV;
    sf::Shader *m_brightPassShader = nullptr;
    std::unique_ptr<sf::Shader> m_vertical;
    bool m_axesDirty = true;
    sf::Shader *m_blurShader = nullptr;
};
