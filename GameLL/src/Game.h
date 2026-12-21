#pragma once
#include "JobSystem.h"
#include "Window.h"
#include "CraftManager.h"
#include "StateManager.h"
#include "SpriteSheet.h"
#include "SoundManager.h"
#include "GUI_Manager.h"
#include "ShaderManager.h"
#include "World.h"
#include "ItemManager.h"
#include "CraftManager.h"
#include "InventoryManager.h"
#include "SkeletonManager.h"

class Game {
public :
    Game();

    ~Game();

    void Update();

    void Render();

    void LateUpdate();

    void RestartClock();

    Window *getWindow();

    // Scripted run for automated smoke tests: a comma-separated list of steps,
    // each run for the given number of frames:
    //   <state>:<frames>            switch to menu, game, paused, developement or examine
    //   press:<binding>:<frames>    fire a binding from binding_config.cfg once
    //   shot:<file.png>:<frames>    save a screenshot of the next frame
    //   hurt:<damage>:<frames>      damage the player, as an enemy hit would
    //   aim:<x>:<y>:<frames>        move the mouse over world position x, y
    //   give:<item>:<amount>:<frames> add Items.cfg items to the inventory
    // e.g. "game:120,press:Player_Moveright:60,press:Player_StopMoveright:10".
    // The window closes after the last step.
    // Returns false if the script cannot be parsed.
    bool SetSmokeScript(const std::string &i_script);

    // Starts new games on Assets/maps/<name>.map. False if there is no such file.
    bool SetStartMap(const std::string &i_name);

    // Seed for the RANDOM map, so a generated layout can be played again.
    void SetMapSeed(std::uint32_t i_seed);
    // True while a smoke script still has steps left.
    bool IsSmokeRunning() const { return m_smokeActive; }

private:
    struct SmokeStep {
        StateType m_state;          // used when m_binding is empty
        std::string m_binding;      // "press:<binding>:<frames>" fires this binding once
        std::string m_screenshot;   // "shot:<file.png>:<frames>" saves the next rendered frame
        int m_damage = 0;           // "hurt:<damage>:<frames>" damages the player
        bool m_aim = false;         // "aim:<x>:<y>:<frames>" moves the mouse to a world position
        sf::Vector2f m_aimAt;
        std::string m_give;         // "give:<item>:<amount>:<frames>" adds items to the inventory
        int m_amount = 0;
        bool m_where = false;       // "where:<frames>" prints the player's position and state
        std::string m_key;          // "key:<KeyName>:<frames>" sends a real key press and release
        unsigned int m_frames;
    };

    void StartSmokeStep();

    void AdvanceSmokeScript();

    // Loads settings.cfg and applies window mode, frame pacing and volume.
    void ApplySettings();

    void CheckVerticalSync();

    bool m_vsyncChecked = false;
    unsigned int m_vsyncSampleFrames = 0;
    float m_vsyncSampleTime = 0.f;

    void PrintSmokeFrameStats() const;

    std::string m_pendingScreenshot;

    std::vector<SmokeStep> m_smokeSteps;
    std::vector<float> m_smokeFrameMs;
    std::size_t m_smokeStep = 0;
    unsigned int m_smokeFrame = 0;
    bool m_smokeActive = false;
    unsigned m_smokeRate = 0;
    sf::Clock m_paceClock;
    sf::Int64 m_smokeElapsedUs = 0, m_smokeSimUs = 0;
    bool m_wasFocused = true;

    JobSystem m_jobs;
    Window m_window;
    StateManager m_stateManager;
    TextureManager m_textureManager;
    SkeletonManager m_skeletonManager;
    SharedContext m_context;
    //system manager must be define before entity manaager to avoid problems with purgin in game engine
    SystemManager m_systemManager;
    FontManager m_fontManager;
    GUI_Manager m_guiManager;
    AudioManager m_audioManager;
    SoundManager m_soundManager;
    ShaderManager m_shaderManager;
    ItemManager m_itemManager;
    CraftManager m_craftManager;
    InventoryManager m_inventoryManager;
    EntityManagerNew m_entityManager;

    World m_world;
    sf::Clock m_clock;
    sf::Clock m_frameClock;
    sf::Time m_elapsed;
    unsigned int manualFrame;
};
