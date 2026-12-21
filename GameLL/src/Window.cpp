#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "lighting/Lighting.h"
#include "Window.h"
#include "Settings.h"
#include "GUI_Manager.h"

namespace {
    sf::FloatRect GetLetterboxViewport(const sf::View &i_view, const sf::Vector2u &i_windowSize) {
        float windowRatio = i_windowSize.x / (float) i_windowSize.y;
        float viewRatio = i_view.getSize().x / (float) i_view.getSize().y;
        float sizeX = 1.f, sizeY = 1.f, posX = 0.f, posY = 0.f;
        if (windowRatio > viewRatio) {
            sizeX = viewRatio / windowRatio;
            posX = (1.f - sizeX) / 2.f;
        } else {
            sizeY = windowRatio / viewRatio;
            posY = (1.f - sizeY) / 2.f;
        }
        return sf::FloatRect(posX, posY, sizeX, sizeY);
    }
}

Window::Window() {
    Setup("GameLL", sf::Vector2u(1920, 1080));
}

Window::Window(const std::string &i_title, const sf::Vector2u &i_size) {
    Setup(i_title, i_size);
}

Window::~Window() { Destroy(); }

sf::FloatRect Window::GetSceneViewSpace() {
    sf::Vector2f viewCenter = m_sceneTexture.getView().getCenter();
    sf::Vector2f viewSize = m_sceneTexture.getView().getSize();
    sf::Vector2f viewSizeHalf(viewSize.x / 2, viewSize.y / 2);
    sf::FloatRect viewSpace(viewCenter - viewSizeHalf, viewSize);
    return viewSpace;
}

void Window::Setup(const std::string &i_title, const sf::Vector2u &i_size) {
    m_windowTitle = i_title;
    m_windowedSize = i_size; // remember the *preferred windowed* size separately
    m_windowSize = i_size; // current/live size — kept in sync from here on
    m_isDone = false;
    m_isFullScreen = false;
    m_isFocused = true;
    m_eventManager.AddCallback(StateType(0), "Fullscreen_toggle", &Window::ToggleFullScreen, this);
    m_eventManager.AddCallback(StateType(0), "Window_close", &Window::Close, this);
    Create();
}

void Window::Create() {
    GAMELL_PROFILE_SCOPE("Window / create");
    auto style = (m_isFullScreen ? sf::Style::Fullscreen : sf::Style::Default);
    sf::VideoMode mode = m_isFullScreen
                             ? sf::VideoMode::getDesktopMode()
                             : sf::VideoMode(m_windowedSize.x, m_windowedSize.y, 32);
    m_window.create(mode, m_windowTitle, style);
    ApplyFramePacing();

    LoadShaders();
    OnResize(m_window.getSize());
}

sf::Vector2u Window::SceneSize() const {
    if (!m_pixelScene || m_windowSize.y == 0) { return m_windowSize; }
    // A whole number of screen pixels per scene pixel, about 270 scene rows high
    // like the game view, so pixel art and everything drawn with it stay crisp.
    const unsigned int scale = std::max(1u, m_windowSize.y / 270u);
    return {std::max(1u, m_windowSize.x / scale), std::max(1u, m_windowSize.y / scale)};
}

void Window::CreateSceneTargets() {
    m_compositeDirty = true;
    GAMELL_PROFILE_SCOPE("Window / resize targets");
    const sf::Vector2u size = SceneSize();
    if (size.x == 0 || size.y == 0) { return; }
    // Resize events arrive continuously while the window is dragged and create()
    // reallocates the GPU target every time, so only do it when the size changed.
    if (m_sceneTexture.getSize() != size) {
        if (m_sceneTexture.create(size.x, size.y)) {
            // the art is pixel art: never interpolate when the scene is blitted
            m_sceneTexture.setSmooth(false);
        }
        // The light map is a soft gradient, not art: at full resolution it renders
        // at half size and smoothing upscales it; a low-resolution scene keeps its
        // own size so lights stay in step with its pixels.
        const sf::Vector2u light = m_pixelScene ? size : sf::Vector2u(std::max(1u, size.x / 2), std::max(1u, size.y / 2));
        if (m_lightmapTexture.create(light.x, light.y)) {
            m_lightmapTexture.setSmooth(true);
        }
        m_postProcessor.OnResize(size.x, size.y);
    }
}

void Window::SetImageStyle(ImageStyle i_style) {
    m_compositeDirty = true;
    m_imageStyle = i_style;
    m_redKeep = 0.f;
    m_dither = 0.f;
    m_curvature = 0.f;
    m_pixelScene = false;
    m_vignetteStrength = 0.9f;
    m_grainStrength = 0.10f;
    m_scanlineStrength = 0.5f;
    m_aberrationStrength = 0.009f;
    if (i_style == ImageStyle::Retro) {
        // Cold, nearly monochrome pixel art on an old monitor: reds stay red,
        // gradients are dithered, the tube bulges a little.
        m_saturation = 0.2f;
        m_tint = {0.9f, 0.97f, 1.03f};
        m_redKeep = 0.9f;
        m_lift = {0.f, 0.008f, 0.016f};
        m_gamma = {0.8f, 0.8f, 0.8f};
        m_gain = {1.05f, 1.05f, 1.05f};
        m_dither = 1.f;
        m_levels = 26.f;
        m_curvature = 0.045f;
        m_pixelScene = true;
        m_vignetteStrength = 1.15f;
        m_grainStrength = 0.07f;
        m_scanlineStrength = 0.3f;
        m_aberrationStrength = 0.005f;
    } else if (i_style == ImageStyle::Realistic) {
        m_saturation = 0.42f;
        m_tint = {0.92f, 1.f, 1.05f};
        m_lift = {0.012f, 0.016f, 0.02f};
        m_gamma = {0.94f, 0.94f, 0.94f};
        m_gain = {1.06f, 1.06f, 1.06f};
    } else {
        m_saturation = 1.f;
        m_tint = {1.f, 1.f, 1.f};
        m_lift = {0.f, 0.f, 0.f};
        m_gamma = {1.f, 1.f, 1.f};
        m_gain = {1.f, 1.f, 1.f};
    }
    CreateSceneTargets();
}

void Window::SetFramePacing(bool i_verticalSync, unsigned int i_frameLimit) {
    m_verticalSync = i_verticalSync;
    m_frameLimit = i_frameLimit;
    m_frameLimitFallback = 0;
    ApplyFramePacing();
}

void Window::SetFrameLimitFallback(unsigned int i_frameLimit) {
    m_frameLimitFallback = i_frameLimit;
    ApplyFramePacing();
}

void Window::ApplyFramePacing() {
    // Without either the loop renders as fast as it can: a full CPU core and as
    // much GPU as it gets, even on a static menu.
    m_window.setVerticalSyncEnabled(m_verticalSync);
    m_window.setFramerateLimit(m_verticalSync ? m_frameLimitFallback : m_frameLimit);
}

void Window::DrawFlash() {
    const sf::Color color = m_feedback.GetFlashColor();
    if (color.a == 0) { return; }
    sf::RectangleShape overlay(sf::Vector2f(static_cast<float>(m_windowSize.x), static_cast<float>(m_windowSize.y)));
    overlay.setFillColor(color);
    m_window.setView(m_uiView);
    m_window.draw(overlay);
}

void Window::LoadShaders() {
    m_compositeDirty = true;
    GAMELL_PROFILE_SCOPE("Window / load shaders");
    if (!m_context || !m_context->m_shaderManager) { return; }
    if (m_context->m_shaderManager->RequireResource("composite")) {
        m_compositeShader = m_context->m_shaderManager->GetResource("composite");
    }
    m_postProcessor.LoadShaders(m_context->m_shaderManager);
}

void Window::OnResize(const sf::Vector2u &i_size) {
    m_compositeDirty = true;
    GAMELL_PROFILE_SCOPE("Window / resize");
    m_windowSize = i_size;
    // Resize events arrive continuously while the window is dragged and
    // create() reallocates the GPU target every time, so only do it when the
    // size actually changed.
    CreateSceneTargets();
    m_uiView.reset(sf::FloatRect(0, 0, (float) i_size.x, (float) i_size.y));
    //logic of all interfaces scaling 


    if (m_context && m_context->m_guiManager) {
        m_context->m_guiManager->OnResize(i_size);
    }
    // After the GUI, never before: state layout code reads the already-rescaled
    // element sizes and positions.
    if (m_context && m_context->m_stateManager) {
        m_context->m_stateManager->OnResize(i_size);
    }
    m_gameView.setViewport(GetLetterboxViewport(m_gameView, i_size));
}

void Window::Destroy() {
    m_window.close();
}

void Window::Update() {
    GAMELL_PROFILE_SCOPE("Input / window events and bindings");
    sf::Event event;
    bool toggleFullscreen = false;
    while (m_window.pollEvent(event)) {
        if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::F7) {
            m_lightDebug = (m_lightDebug + 1) % unsigned(Lighting::Overlay::Count);
        }
        // Alt+Enter switches fullscreen (handled here: bindings have no modifiers, and
        // Enter alone must still accept menu items).
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter && event.key.alt) {
            toggleFullscreen = true;
            continue;
        }
        if (event.type == sf::Event::LostFocus) {
            m_isFocused = false;
            // Keys are read with sf::Keyboard::isKeyPressed, which sees the whole
            // keyboard: without this the player kept moving while typing elsewhere.
            m_eventManager.setFocus(false);
        } else if (event.type == sf::Event::GainedFocus) {
            m_isFocused = true;
            m_eventManager.setFocus(m_isFocused);
        } else if (event.type == sf::Event::Resized) {
            OnResize({event.size.width, event.size.height});
        }
        m_eventManager.HandleEvent(event);
    }
    m_eventManager.Update();
    if (toggleFullscreen) {
        ToggleFullScreen(nullptr);
        Settings &settings = Settings::Get();
        settings.m_fullscreen = m_isFullScreen;
        settings.Save();
    }
}

sf::RenderWindow *Window::GetRenderWindow() {
    return &m_window;
}

void Window::ToggleFullScreen(EventDetails *i_details) {
    m_isFullScreen = !m_isFullScreen;
    Destroy();
    Create();
}

void Window::BeginDraw(bool i_drawScene) {
    GAMELL_PROFILE_SCOPE("Rendering / clear");
    m_window.clear(sf::Color::Black);
    GAMELL_PROFILE_GPU_BEGIN();
    m_lightmapReady = false;
    if (!i_drawScene) { return; }
    m_sceneTexture.clear(sf::Color::Black);
    // A state without a completed light map needs no multiply pass.
}

void Window::EndDraw() {
    // SFML 2 performs both the swap and any FPS limiter sleep inside display().
    // Keep its pacing intact. These plots describe requests, not measured GPU time.
    GAMELL_PROFILE_PLOT("Window / VSync requested", m_verticalSync);
    GAMELL_PROFILE_PLOT("Window / FPS limit", m_verticalSync ? m_frameLimitFallback : m_frameLimit);
    GAMELL_PROFILE_GPU_COLLECT();
    GAMELL_PROFILE_DISPLAY(m_verticalSync, m_verticalSync ? m_frameLimitFallback : m_frameLimit);
    m_window.display();
}
// Multiplies the light map into the scene in place. No shader: the map already
// carries the ambient level, so a multiply blend darkens everything the lights
// did not reach, and it still works on a driver with no GLSL at all.
void Window::ApplyLightmap() {
    GAMELL_PROFILE_SCOPE("Lighting / Composite");
    if (!m_lightingEnabled || !m_lightmapReady) { return; }
    const sf::Vector2u lightSize = m_lightmapTexture.getSize();
    const sf::Vector2u sceneSize = m_sceneTexture.getSize();
    if (lightSize.x == 0 || lightSize.y == 0 || sceneSize.x == 0 || sceneSize.y == 0) { return; }
    GAMELL_PROFILE_GPU("GPU / Lightmap multiply");
    GAMELL_PROFILE_COUNT(targetSwitches, 1);
    m_sceneTexture.setView(m_sceneTexture.getDefaultView());
    sf::Sprite lightmap(m_lightmapTexture.getTexture());
    lightmap.setScale(static_cast<float>(sceneSize.x) / lightSize.x, static_cast<float>(sceneSize.y) / lightSize.y);
    const bool debugMap = m_lightDebug >= unsigned(Lighting::Overlay::Lightmap);
    m_sceneTexture.draw(lightmap, debugMap ? sf::BlendNone : sf::BlendMultiply);
    m_sceneTexture.display();
}

void Window::DisplayScene() {
    GAMELL_PROFILE_SCOPE("Rendering / scene composite");
    if (m_lightingEnabled && m_lightmapReady) { ApplyLightmap(); }
    else {
        GAMELL_PROFILE_SCOPE("Rendering / finish scene texture");
        m_sceneTexture.display();
    }
    // After the light map, so the bright pass sees the lit image: a lit
    // surface glows, one left in the dark does not.
    if (m_lightDebug < unsigned(Lighting::Overlay::Lightmap)) { m_postProcessor.ApplyBloom(m_sceneTexture, m_bloomThreshold, m_bloomIntensity); }
    sf::Sprite full(m_sceneTexture.getTexture());
    // A low-resolution scene is blown up to the window with whole, sharp pixels.
    full.setScale(static_cast<float>(m_windowSize.x) / static_cast<float>(m_sceneTexture.getSize().x),
                  static_cast<float>(m_windowSize.y) / static_cast<float>(m_sceneTexture.getSize().y));
    // Not getDefaultView(): SFML keeps that at the size the window was
    // created with, so after a resize the scene was drawn at the wrong scale
    // and left the rest of the window uncovered. At a 984x611 client on a
    // window created at 1920x1080 it reached about half of each axis.
    // m_uiView is reset to the live window size on every resize, which is
    // what a full screen pass needs.
    m_window.setView(m_uiView);

    GAMELL_PROFILE_SCOPE("Shaders / Composite Pass");
    GAMELL_PROFILE_GPU("GPU / Composite");
    GAMELL_PROFILE_COUNT(targetSwitches, 1);
    if (m_compositeShader && m_lightDebug < unsigned(Lighting::Overlay::Lightmap)) {
        GAMELL_PROFILE_COUNT(shaderPasses, 1);
        GAMELL_PROFILE_COUNT(shaderChanges, 1);
        if (m_compositeDirty) {
            GAMELL_PROFILE_SCOPE("Shaders / composite parameters");
            m_compositeShader->setUniform("texture", sf::Shader::CurrentTexture);
            m_compositeShader->setUniform("resolution", sf::Glsl::Vec2((float) m_windowSize.x, (float) m_windowSize.y));
            m_compositeShader->setUniform("vignetteStrength", m_vignetteStrength);
            m_compositeShader->setUniform("grainStrength", m_grainStrength);
            m_compositeShader->setUniform("aberrationStrength", m_aberrationStrength);
            m_compositeShader->setUniform("scanlineStrength", m_scanlineStrength);
            m_compositeShader->setUniform("lift", m_lift);
            m_compositeShader->setUniform("gamma", m_gamma);
            m_compositeShader->setUniform("gain", m_gain);
            m_compositeShader->setUniform("saturation", m_saturation);
            m_compositeShader->setUniform("tint", m_tint);
            m_compositeShader->setUniform("redKeep", m_redKeep);
            m_compositeShader->setUniform("dither", m_dither);
            m_compositeShader->setUniform("levels", m_levels);
            m_compositeShader->setUniform("curvature", m_curvature);
            m_compositeShader->setUniform("pixelSize", static_cast<float>(m_windowSize.y) /
                                                       static_cast<float>(std::max(1u, m_sceneTexture.getSize().y)));
            m_compositeDirty = false;
        }
        m_compositeShader->setUniform("time", m_fxClock.getElapsedTime().asSeconds());
        m_window.draw(full, m_compositeShader);
    } else {
        m_window.draw(full);
    }
}

bool Window::IsDone() { return m_isDone; }
bool Window::IsFullScreen() { return m_isFullScreen; }
sf::Vector2u Window::GetWindowSize() { return m_windowSize; }
Textbox *Window::GetTextbox() { return &m_textbox; }

void Window::Draw(sf::Drawable &i_drawable) {
    m_window.draw(i_drawable);
}

void Window::Close(EventDetails *i_details) {
    m_isDone = true;
}

EventManager *Window::GetEventManager() {
    return &m_eventManager;
}

sf::FloatRect Window::GetViewSpace() {
    sf::Vector2f viewCenter = m_window.getView().getCenter();
    sf::Vector2f viewSize = m_window.getView().getSize();
    sf::Vector2f viewSizeHalf(viewSize.x / 2, viewSize.y / 2);
    sf::FloatRect viewSpace(viewCenter - viewSizeHalf, viewSize);
    return viewSpace;
}

sf::FloatRect Window::GetGameViewSpace() {
    sf::Vector2f viewCenter = m_gameView.getCenter();
    sf::Vector2f viewSize = m_gameView.getSize();
    return sf::FloatRect(viewCenter - viewSize / 2.f, viewSize);
}

sf::Vector2u &Window::GetWindowedSize() {
    return m_windowedSize;
}

void Window::SetGameViewSize(const sf::Vector2f &i_size) {
    m_gameView.setSize(i_size);
    OnResize(m_windowSize);
}

void Window::SetSharedContext(SharedContext *i_context) {
    m_context = i_context;
    LoadShaders();
}

SharedContext *Window::GetSharedContext() {
    return m_context;
}

bool Window::IsFocused() { return m_isFocused; }
