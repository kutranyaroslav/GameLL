#pragma once
#include "ScreenFeedback.h"
#include "Textbox.h"
#include "EventManager.h"
#include "PostProcessor.h"
#include <string>

struct SharedContext;

class Window {
public:
    Window();

    Window(const std::string &i_title, const sf::Vector2u &i_size);

    ~Window();

    bool IsFocused();

    bool IsDone();

    bool IsFullScreen();

    bool IsFocused() const { return m_isFocused; }

    // i_drawScene false skips clearing the scene and light map textures, for
    // frames where no state draws the world.
    void BeginDraw(bool i_drawScene = true);

    void EndDraw();

    void DisplayScene();

    void Update();

    void ToggleFullScreen(EventDetails *i_details);

    // Frame pacing, applied now and whenever the window is recreated.
    // i_frameLimit caps frames per second while vertical sync is off (0 = none).
    void SetFramePacing(bool i_verticalSync, unsigned int i_frameLimit);

    bool IsVerticalSync() const { return m_verticalSync; }

    // A frame cap used alongside vertical sync when the driver ignores it.
    void SetFrameLimitFallback(unsigned int i_frameLimit);

    ScreenFeedback &GetFeedback() { return m_feedback; }

    // Draws the current feedback flash over the whole window, if there is one.
    void DrawFlash();

    void Close(EventDetails *i_details = nullptr);

    void Draw(sf::Drawable &i_drawable);

    void SetGameViewSize(const sf::Vector2f &i_size);

    void SetSharedContext(SharedContext *i_context);

    void SetVignetteStrength(float i_v) { m_vignetteStrength = i_v; m_compositeDirty = true; }
    void SetGrainStrength(float i_v) { m_grainStrength = i_v; m_compositeDirty = true; }
    void SetAberrationStrength(float i_v) { m_aberrationStrength = i_v; m_compositeDirty = true; }
    void SetScanlineStrength(float i_v) { m_scanlineStrength = i_v; m_compositeDirty = true; }

    void SetColorGrade(const sf::Glsl::Vec3 &i_lift, const sf::Glsl::Vec3 &i_gamma, const sf::Glsl::Vec3 &i_gain) {
        m_lift = i_lift;
        m_gamma = i_gamma;
        m_gain = i_gain;
        m_compositeDirty = true;
    }

    // Colour look of the game world: Realistic (desaturated and cool, like the
    // main menu's camera footage) or Classic (the art's own colours).
    enum class ImageStyle { Classic = 0, Realistic = 1, Retro = 2 };

    void SetImageStyle(ImageStyle i_style);

    ImageStyle GetImageStyle() const { return m_imageStyle; }

    void SetBloomThreshold(float i_v) { m_bloomThreshold = i_v; }
    void SetBloomIntensity(float i_v) { m_bloomIntensity = i_v; }

    SharedContext *GetSharedContext();

    sf::Vector2u GetWindowSize();

    EventManager *GetEventManager();

    sf::RenderWindow *GetRenderWindow();

    Textbox *GetTextbox();

    sf::FloatRect GetViewSpace();

    sf::FloatRect GetGameViewSpace();

    sf::Vector2u &GetWindowedSize();

    sf::View *GetUIView() { return &m_uiView; }
    sf::View *GetGameView() { return &m_gameView; }
    sf::RenderTexture *GetSceneTexture() { return &m_sceneTexture; }
    sf::RenderTexture *GetLightmapTexture() { return &m_lightmapTexture; }
    void FinishLightmap() { m_lightmapTexture.display(); m_lightmapReady = true; }
    void SetLightingEnabled(bool i_on) { m_lightingEnabled = i_on; }
    bool LightingEnabled() const { return m_lightingEnabled; }
    unsigned LightDebugMode() const { return m_lightDebug; }

    sf::FloatRect GetSceneViewSpace();

private:
    void Setup(const std::string &i_title, const sf::Vector2u &i_size);

    void Destroy();

    void Create();

    void ApplyFramePacing();

    void OnResize(const sf::Vector2u &i_size);

    void LoadShaders();

    void ApplyLightmap();

    EventManager m_eventManager;
    SharedContext *m_context = nullptr;
    Textbox m_textbox;
    sf::RenderWindow m_window;
    sf::Vector2u m_windowSize;
    std::string m_windowTitle;
    bool m_isDone = false;
    bool m_isFocused;
    bool m_verticalSync = true;
    ScreenFeedback m_feedback;
    unsigned int m_frameLimit = 0;
    unsigned int m_frameLimitFallback = 0;
    bool m_isFullScreen;
    sf::Vector2u m_windowedSize;
    sf::View m_uiView;
    sf::View m_gameView;
    //Scenes 
    sf::RenderTexture m_sceneTexture;
    // Multiplied over the scene before the bloom pass, so only what the
    // light actually reaches can glow.
    sf::RenderTexture m_lightmapTexture;
    bool m_lightmapReady = false;

    sf::Shader *m_compositeShader = nullptr;
    bool m_compositeDirty = true;
    bool m_compositeReady = false;
    sf::Clock m_fxClock;
    float m_vignetteStrength = 0.9f;
    float m_grainStrength = 0.10f;

    float m_aberrationStrength = 0.009f;
    float m_scanlineStrength = 0.5f;
    sf::Glsl::Vec3 m_lift{0.f, 0.f, 0.f};
    sf::Glsl::Vec3 m_gamma{1.f, 1.f, 1.f};
    sf::Glsl::Vec3 m_gain{1.f, 1.f, 1.f};
    float m_saturation = 1.f;
    sf::Glsl::Vec3 m_tint{1.f, 1.f, 1.f};
    ImageStyle m_imageStyle = ImageStyle::Classic;
    float m_redKeep = 0.f;
    float m_dither = 0.f;
    float m_levels = 26.f;
    float m_curvature = 0.f;
    bool m_pixelScene = false;  // render the world at low resolution and scale it up

    // The scene's render size: the window, or a whole fraction of it for pixel styles.
    sf::Vector2u SceneSize() const;

    void CreateSceneTargets();

    PostProcessor m_postProcessor;
    float m_bloomThreshold = 0.1f;
    float m_bloomIntensity = 0.2f;
    unsigned m_lightDebug = 0;
    bool m_lightingEnabled = true;
};
