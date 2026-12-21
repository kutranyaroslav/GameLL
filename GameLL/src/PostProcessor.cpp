#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "PostProcessor.h"
#include <cstdlib>

void PostProcessor::LoadShaders(ShaderManager *i_shaderMgr) {
    if (!i_shaderMgr) { return; }
    if (i_shaderMgr->RequireResource("brightpass")) {
        m_brightPassShader = i_shaderMgr->GetResource("brightpass");
        if (m_brightPassShader) { m_brightPassShader->setUniform("texture", sf::Shader::CurrentTexture); }
        m_threshold = -1.f;
    }
    if (i_shaderMgr->RequireResource("blur")) {
        m_blurShader = i_shaderMgr->GetResource("blur");
        // Two immutable directions avoid a synchronous uniform update on each pass.
        m_vertical.reset(i_shaderMgr->Load(i_shaderMgr->GetPath("blur")));
        if (m_vertical) { m_vertical->setUniform("texture", sf::Shader::CurrentTexture); }
        m_axesDirty = true;
        if (m_blurShader) { m_blurShader->setUniform("texture", sf::Shader::CurrentTexture); }
    }
}

void PostProcessor::OnResize(unsigned int i_w, unsigned int i_h) {
    GAMELL_PROFILE_SCOPE("PostProcessor::OnResize");
    const char *quality = std::getenv("GAMELL_BLOOM_SCALE");
    const unsigned divisor = quality && std::string(quality) == "4" ? 4u : 2u;
    const unsigned w = std::max(1u,i_w/divisor), h = std::max(1u,i_h/divisor);
    if (m_ready && m_brightPass.getSize() == sf::Vector2u(w,h)) { return; }
    m_ready = m_brightPass.create(w,h) && m_blurH.create(w,h) && m_blurV.create(w,h);
    if (m_ready) {
        m_brightPass.setSmooth(true);
        m_blurH.setSmooth(true);
    }
    m_axesDirty = true;
}

void PostProcessor::ApplyBloom(sf::RenderTexture &i_sceneRT, float i_threshold, float i_intensity) {
    GAMELL_PROFILE_SCOPE("Shaders / Bloom Pass");
    if (!m_ready || !m_brightPassShader || !m_blurShader) { return; }
    GAMELL_PROFILE_GPU("GPU / Bloom");
    GAMELL_PROFILE_COUNT(shaderPasses, 3);
    GAMELL_PROFILE_COUNT(shaderChanges, m_vertical ? 3 : 2);
    GAMELL_PROFILE_COUNT(targetSwitches, 4);

    sf::Sprite sceneSprite(i_sceneRT.getTexture());
    sceneSprite.setScale(
        (float) m_brightPass.getSize().x / i_sceneRT.getSize().x,
        (float) m_brightPass.getSize().y / i_sceneRT.getSize().y);
    {
        GAMELL_PROFILE_SCOPE("Bloom / bright pass");
        if (m_threshold != i_threshold) {
            m_brightPassShader->setUniform("threshold", i_threshold);
            m_threshold = i_threshold;
        }
        m_brightPass.draw(sceneSprite, sf::RenderStates(sf::BlendNone, sf::Transform::Identity, nullptr, m_brightPassShader));
        m_brightPass.display();
    }
    {
        GAMELL_PROFILE_SCOPE("Bloom / two-pass blur");
        const sf::Glsl::Vec2 vertical(0.f, 1.f / m_blurV.getSize().y);
        if (m_axesDirty || !m_vertical) {
            GAMELL_PROFILE_SCOPE("Bloom / update axes");
            m_blurShader->setUniform("direction", sf::Glsl::Vec2(1.f / m_blurH.getSize().x, 0.f));
            if (m_vertical) { m_vertical->setUniform("direction", vertical); }
            m_axesDirty = false;
        }
        {
            GAMELL_PROFILE_SCOPE("Bloom / horizontal");
            m_blurH.draw(sf::Sprite(m_brightPass.getTexture()), sf::RenderStates(sf::BlendNone, sf::Transform::Identity, nullptr, m_blurShader));
            m_blurH.display();

        }
        GAMELL_PROFILE_SCOPE("Bloom / vertical");
        if (!m_vertical) { m_blurShader->setUniform("direction", vertical); }
        m_blurV.draw(sf::Sprite(m_blurH.getTexture()), sf::RenderStates(sf::BlendNone, sf::Transform::Identity, nullptr, m_vertical ? m_vertical.get() : m_blurShader));
        m_blurV.display();
    }
    GAMELL_PROFILE_SCOPE("Bloom / composite");
    sf::Sprite bloomSprite(m_blurV.getTexture());
    bloomSprite.setScale(
        (float) i_sceneRT.getSize().x / m_blurV.getSize().x,
        (float) i_sceneRT.getSize().y / m_blurV.getSize().y);
    bloomSprite.setColor(sf::Color(255, 255, 255, (sf::Uint8) (255 * i_intensity)));
    i_sceneRT.draw(bloomSprite, sf::RenderStates(sf::BlendAdd));
    i_sceneRT.display();
}
