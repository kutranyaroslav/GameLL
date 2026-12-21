#pragma once
#include "TextureManager.h"
#include "SystemManager.h"
#include "EntityManagerNew.h"
#include "FontManager.h"
#include "ShaderManager.h"
#include "dev/ErrorLogManager.h"
#include "ItemManager.h"
#include "CraftManager.h"
#include "Window.h"
#include "InventoryManager.h"
#include "SkeletonManager.h"

class World;
class GUI_Manager;
class EntityManager;
class StateManager;
class AudioManager;
class SoundManager;

class Map;

class BaseState {
    friend class StateManager;

public:
    BaseState(StateManager *i_stateManager) : m_stateManager(i_stateManager),
                                              m_transparent(false),
                                              m_transcendent(false) {
    }

    virtual ~BaseState() {
    };

    virtual void onCreate() = 0;

    virtual void onDestroy() = 0;

    virtual void Activate() = 0;

    virtual void Deactivate() = 0;

    virtual void Update(const sf::Time &i_time) = 0;

    virtual void Draw() = 0;

    // Drawn straight to the window after the scene has been post processed.
    // For screen space furniture that should not pick up grain, vignette,
    // bloom or lighting, the same way the GUI does not.
    // Drawn after the GUI, on top of everything (menus that are not GUI elements).
    virtual void DrawAboveGUI() {
    }

    virtual void DrawOverlay() {
    }

    // Called after the window resized AND the GUI has been rescaled. States that
    // position elements by hand override this to re-run their layout.
    virtual void OnResize(const sf::Vector2u &i_size) {
    }

    void SetTransparent(const bool &i_transparent) {
        m_transparent = i_transparent;
    }

    bool IsTransparent() const { return m_transparent; }

    // True for states that draw the world into the window's scene texture. When
    // no visible state does, the frame skips the scene, light map, bloom and
    // composite passes entirely.
    virtual bool DrawsScene() const { return false; }

    void SetTranscendent(const bool &i_transcendent) {
        m_transcendent = i_transcendent;
    }

    bool IsTranscendent() const { return m_transcendent; }
    StateManager *GetStateManager() { return m_stateManager; }
    StateType GetState() { return m_state; }
    sf::View *GetView() { return m_view; }

protected:
    StateType m_state;
    sf::View *m_view = nullptr;
    StateManager *m_stateManager;
    std::vector<std::string> m_dynamicCallbacks;
    bool m_transparent;
    bool m_transcendent;
};


enum class StateType {
    Intro = 1, MainMenu, Game, Paused, GameOver, Credits, Developement, FieldTerminal, Examine
};

class StateManager;

class JobSystem;
struct SharedContext {
    JobSystem *m_jobs = nullptr;
    bool m_mapLoaded = false; // Discard the loading interval at the next clock restart.
    SharedContext() : m_wind(nullptr), m_eventManager(nullptr), m_textbox(nullptr),
                      m_textureManager(nullptr), m_stateManager(nullptr),
                      m_entityManager(nullptr), m_shaderManager(nullptr),
                      m_systemManager(nullptr), m_fontManager(nullptr),
                      m_guiManager(nullptr), m_soundManager(nullptr),
                      m_audioManager(nullptr),m_skeletonManager(nullptr),
                      // States call LogException/createFile through this from their catch blocks.
                      m_errorLogManager(ErrorLogManager::GetInstance()),
                      m_world(nullptr), m_itemManager(nullptr), m_craftManager(nullptr),
                      m_inventoryManager(nullptr), m_readNotes() {
    }

    Window *m_wind;
    EventManager *m_eventManager;
    ShaderManager *m_shaderManager;
    Textbox *m_textbox;
    TextureManager *m_textureManager;
    StateManager *m_stateManager;
    EntityManagerNew *m_entityManager;
    SystemManager *m_systemManager;
    FontManager *m_fontManager;
    GUI_Manager *m_guiManager;
    SoundManager *m_soundManager;
    AudioManager *m_audioManager;
    ErrorLogManager *m_errorLogManager;
    World *m_world;
    ItemManager *m_itemManager;
    CraftManager *m_craftManager;
    InventoryManager *m_inventoryManager;
    SkeletonManager * m_skeletonManager;
    std::vector<std::string> m_readNotes;
};

using StateContainer = std::vector<std::pair<StateType, BaseState *> >;
using TypeContainer = std::vector<StateType>;
using StateFactory = std::unordered_map<StateType, std::function<BaseState*(void)> >;

class StateManager {
public:
    StateManager(SharedContext *i_shared);

    ~StateManager();

    void Update(const sf::Time &i_time);

    void Draw();

    void DrawOverlay();

    void DrawAboveGUI();

    StateContainer::iterator FirstVisibleState();

    // Whether any state that will be drawn this frame draws the world scene.
    bool VisibleStatesDrawScene();

    void ProcessRequests();

    void ExamineItem(Items::ItemId item);

    void ReadNote(const std::string &textId);

    void CloseExamine(StateType returnState);

    void ClearStates();

    bool HasState(const StateType &i_type);

    void SwitchTo(const StateType &i_type);

    void Remove(const StateType &i_type);

    void OnResize(const sf::Vector2u &i_size);

    BaseState *GetState(StateType i_type);

    SharedContext *GetSharedContext();

    BaseState *GetCurrentState();

private:
    void CreateState(const StateType &i_type);

    void RemoveState(const StateType &i_type);

    template<class T>
    void RegisterState(const StateType &i_type) {
        m_stateFactory[i_type] = [this]()-> BaseState * {
            return new T(this);
        };
    }

    enum class ExamineRequest { None, Item, Note, Close };

    ExamineRequest m_examineRequest = ExamineRequest::None;
    Items::ItemId m_examineItem = Items::INVALID_ITEM_ID;
    std::string m_examineTextId;
    StateType m_examineReturnState = StateType::Game;
    BaseState *m_currentState = nullptr;
    SharedContext *m_shared;
    StateContainer m_states;
    TypeContainer m_toRemove;
    StateFactory m_stateFactory;
};
