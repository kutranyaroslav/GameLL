#include "dev/Profiler.h"
#include "dev/TracyGL.h"
#include "State_Game.h"
#ifdef GAMELL_ENABLE_3D
#include "Model3D/ECS.h"
#include <cstdlib>
#include <iomanip>
#endif
#include "Gamepad.h"
#include "SoundProps.h"
#include "MapGenerator.h"
#include "SoundManager.h"
#include <random>
#include <chrono>
#include <cstring>
#include <iostream>
#include <iterator>
#include <sstream>
#include "InputNames.h"
#include <algorithm>
#include "S_Movement.h"
#include "S_NPC.h"
#include "S_HP.h"
#include "S_Collision.h"
#include "C_SpriteSheet.h"
#include "C_State.h"
#include "C_Movable.h"
#include "C_Weapon.h"
#include "S_Weapon.h"
#include "S_Lighting.h"
#include "S_Renderer.h"
#include "GUI_Manager.h"
#include "C_Inventory.h"
#include "World.h"
#include <cmath>

#include "C_Weapon.h"
#include "S_Weapon.h"

State_Game::State_Game(StateManager *i_stateManager) : BaseState(i_stateManager),
                                                       m_spriteSheet(
                                                           i_stateManager->GetSharedContext()->m_textureManager) {
}

void State_Game::onCreate() {
    m_state = StateType::Game;
    Textbox *textboxTest = m_stateManager->GetSharedContext()->m_textbox;
    EventManager *evMgr = m_stateManager->GetSharedContext()->m_eventManager;
    GUI_Manager *gui = m_stateManager->GetSharedContext()->m_guiManager;
    gui->LoadInterface(StateType::MainMenu, "MainMenu.interface", "MainMenu");
    m_stateManager->GetSharedContext()->m_wind->GetRenderWindow()->setView(
        *m_stateManager->GetSharedContext()->m_wind->GetGameView());
    m_view = m_stateManager->GetSharedContext()->m_wind->GetGameView();
    sf::Vector2u windowSize = m_stateManager->GetSharedContext()->m_wind->GetRenderWindow()->getSize();
    Binding *terminalBinding = new Binding("OpenFieldTerminal");
    terminalBinding->BindEvent(EventType::KeyDown, EventInfo(sf::Keyboard::I));
    if (evMgr->AddBinding(terminalBinding)) {
        evMgr->AddCallback(StateType::Game, "OpenFieldTerminal", &State_Game::OpenFieldTerminal, this);
        m_dynamicCallbacks.push_back("OpenFieldTerminal");
    } else { delete terminalBinding; }
    evMgr->AddCallback(StateType::Game, "Key_Escape", &State_Game::MainMenu, this);
    evMgr->AddCallback(StateType::Game, "Key_P", &State_Game::Pause, this);
    evMgr->AddCallback(StateType::Game, "Player_Moveleft", &State_Game::Move, this);
    evMgr->AddCallback(StateType::Game, "Player_Moveright", &State_Game::Move, this);
    evMgr->AddCallback(StateType::Game, "Player_Moveup", &State_Game::Move, this);
    evMgr->AddCallback(StateType::Game, "Player_Movedown", &State_Game::Move, this);

    evMgr->AddCallback(StateType::Game, "Player_StopMoveleft", &State_Game::Stop, this);
    evMgr->AddCallback(StateType::Game, "Player_StopMoveright", &State_Game::Stop, this);
    evMgr->AddCallback(StateType::Game, "Player_StopMoveup", &State_Game::Stop, this);
    evMgr->AddCallback(StateType::Game, "Player_StopMovedown", &State_Game::Stop, this);
    evMgr->AddCallback(StateType::Game, "Key_LeftControl", &State_Game::TempCrouch, this);
    evMgr->AddCallback(StateType::Game, "Key_T", &State_Game::TempTargeting, this);
    for (const auto &[name, callback]: m_weaponCallbacks) { evMgr->AddCallback(StateType::Game, name, callback, this); }
    // Game controller: the left stick moves (UpdateMovementInput), buttons as in binding_config.cfg.
    evMgr->AddCallback(StateType::Game, "Pad_Crouch", &State_Game::TempCrouch, this);
    evMgr->AddCallback(StateType::Game, "Pad_Aim", &State_Game::TempTargeting, this);
    evMgr->AddCallback(StateType::Game, "Pad_Pause", &State_Game::Pause, this);
    // Map/tileset setup, m_player and the system wiring used to live here, but onCreate()
    // only ever runs once per state instance (StateManager keeps states alive and reuses
    // them - see Activate() for why that matters). Moved to Activate() so it re-runs every
    // time this state becomes active again, not just the first time it's created.

    Activate();
}

void State_Game::onDestroy() {
    EventManager *evMgr = m_stateManager->GetSharedContext()->m_eventManager;
    evMgr->RemoveCallback(StateType::Game, "Key_Escape");
    evMgr->RemoveCallback(StateType::Game, "Key_P");
    for (const auto &weaponCallback: m_weaponCallbacks) { evMgr->RemoveCallback(StateType::Game, weaponCallback.first); }
    evMgr->RemoveCallback(StateType::Game, "Mouse_Left");
    evMgr->RemoveCallback(StateType::Game, "Key_T");
    for (const char *pad: {"Pad_Attack", "Pad_Crouch", "Pad_Aim", "Pad_Pause"}) {
        evMgr->RemoveCallback(StateType::Game, pad);
    }
    for (const std::string &callback: m_dynamicCallbacks) {
        evMgr->RemoveCallback(StateType::Game, callback);
        evMgr->RemoveBinding(callback);
    }
    m_dynamicCallbacks.clear();
    if (m_hudFont && m_stateManager->GetSharedContext()->m_fontManager) {
        m_stateManager->GetSharedContext()->m_fontManager->ReleaseResource("Main");
        m_hudFont = nullptr;
    }
}

void State_Game::Update(const sf::Time &i_time) {
    GAMELL_PROFILE_SCOPE("State_Game::Update");
    GAMELL_PROFILE_COUNT(simulationSteps, 1);
    GAMELL_PROFILE_COUNT(simulationSeconds, i_time.asMicroseconds() / 1.e6);
    SharedContext *context = m_stateManager->GetSharedContext();
    m_controlsHint = std::max(0.f, m_controlsHint - i_time.asSeconds());
    m_messageTime = std::max(0.f, m_messageTime - i_time.asSeconds());
    UpdateCamera();
    UpdateMovementInput();
    context->m_systemManager->Update(i_time.asSeconds());
    EntityManagerNew *entities = m_stateManager->GetSharedContext()->m_entityManager;
}

void State_Game::Draw() {
    GAMELL_PROFILE_SCOPE("State_Game::Draw");
    SharedContext *ctx = m_stateManager->GetSharedContext();
    sf::RenderTexture *scene = ctx->m_wind->GetSceneTexture();
    scene->setView(*m_view);
    // Built once per frame, after the view is set, because the lights are
    // placed in world coordinates.
    ctx->m_systemManager->DrawLighting(ctx->m_wind);
    // Into the scene, so the bright pass can pick the particles up.
    ctx->m_systemManager->DrawParticles(ctx->m_wind);
    if (auto *renderer = ctx->m_systemManager->GetSystem<S_Renderer>(System::Renderer)) {
        renderer->RenderWorld(*scene, scene->getView(), ctx->m_world);
    } else {
        for (unsigned layer=0; layer<Sheet::Num_Layers; ++layer) {
            ctx->m_world->Draw(*scene,scene->getView(),layer);
        }
    }
    // Bullet holes, blood, tracers and muzzle flashes on top of the world.
    if (auto *weapons = ctx->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        weapons->RenderEffects(ctx->m_wind);
    }
    if (ctx->m_wind->LightDebugMode() && ctx->m_world->GetCurrentMap()) {
        if (auto *lighting = ctx->m_systemManager->GetSystem<S_Lighting>(System::Lighting)) {
            lighting->DrawDebug(*scene, *ctx->m_world->GetCurrentMap());
        }
    }
}

void State_Game::Activate() {
    GAMELL_PROFILE_SCOPE("State_Game::Activate");
    // just for the test delete after
    World *world = m_stateManager->GetSharedContext()->m_world;

    if (!world->GetCurrentMap()) {
        const std::string targetMap = world->GetStartMap();
        if (targetMap == MapGenerator::RandomMapName) {
            // A new facility every game (or the --seed one).
            const std::uint32_t seed = world->GetSeed() ? world->GetSeed() : std::random_device{}();
            const MapGenerator::Result made = MapGenerator::Generate(seed);
            std::cout << "Generated a random map (seed " << seed << "): " << made.m_rooms << " rooms, "
                      << made.m_enemies << " enemies, " << made.m_pickups << " pickups" << std::endl;
        }

        if (!world->HasMap(targetMap)) {
            world->AddMap(targetMap);
        }

        // Read and decode plain PNGs in waves, then register only
        // the tilesets it uses (the editor adds the rest when it opens).
        const auto loadStart = std::chrono::steady_clock::now();
        auto *textures = m_stateManager->GetSharedContext()->m_textureManager;
        textures->Prefetch(world->TexturesUsedBy(targetMap), m_stateManager->GetSharedContext()->m_jobs);
        world->AddUsedTilesets(targetMap);
        world->LoadMap(targetMap);
        textures->DropPrefetched();
        m_stateManager->GetSharedContext()->m_mapLoaded = true;
        std::cout << "Loaded " << targetMap << " in " << std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - loadStart).count() << " ms" << std::endl;
    }

    Map *map = world->GetCurrentMap();
    if (!map) {
        m_player = -1;
        return;
    }

    m_player = map->GetPlayerId();

    auto *systems = m_stateManager->GetSharedContext()->m_systemManager;
    systems->GetSystem<S_Movement>(System::Movement)->SetWorld(world);
    systems->GetSystem<S_Collision>(System::Collision)->SetWorld(world);
    systems->GetSystem<S_HP>(System::Health)->SetPlayer(m_player);
    if (m_stateManager->GetSharedContext()->m_inventoryManager->HasItem(6)) {
        C_Weapon *weapon = m_stateManager->GetSharedContext()->m_entityManager->
                GetComponent<C_Weapon>(m_player, Component::Weapon);
        if (!weapon) { return; }
        weapon->SetWeaponEquiped((true));
        weapon->SetWeaponSelected(6);
    } else {
        m_stateManager->GetSharedContext()->m_inventoryManager->AddItem(6, 1);
    }
}

void State_Game::Deactivate() {
    m_moveLeft = m_moveRight = m_moveUp = m_moveDown = false;
    if (m_player == -1) { return; }
    C_Movable *movable = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_Movable>(
        m_player, Component::Movable);
    if (movable) {
        movable->SetAcceleration(sf::Vector2f(0.f, 0.f));
        movable->SetVelocity(sf::Vector2f(0.f, 0.f));
    }
}

void State_Game::MainMenu(EventDetails *i_details) {
    m_stateManager->SwitchTo(StateType::MainMenu);
}

void State_Game::Pause(EventDetails *i_details) {
    m_stateManager->SwitchTo(StateType::Paused);
}

void State_Game::OpenFieldTerminal(EventDetails *i_details) {
    m_stateManager->SwitchTo(StateType::FieldTerminal);
}


void State_Game::UpdateCamera() {
    GAMELL_PROFILE_SCOPE("State_Game::UpdateCamera");
    if (m_player == -1) { return; }
    if (!m_stateManager->GetSharedContext()->m_world->GetCurrentMap()) { return; }
    SharedContext *context = m_stateManager->GetSharedContext();
    C_Position *pos = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_Position>
            (m_player, Component::Position);
    if (!pos) { return; } // m_player id is stale (e.g. purged by a map switch) - nothing to follow this frame
    m_view->setCenter(pos->GetPosition());
    sf::FloatRect viewSpace = context->m_wind->GetGameViewSpace();
    if (viewSpace.left <= 0) {
        m_view->setCenter(viewSpace.width / 2, m_view->getCenter().y);
        context->m_wind->GetRenderWindow()->setView(*m_view);
    } else if (viewSpace.left + viewSpace.width > (m_stateManager->GetSharedContext()
                   ->m_world->GetCurrentMap()->GetMapSize().x) * Sheet::Tile_Size) {
        m_view->setCenter(
            ((m_stateManager->GetSharedContext()->m_world->GetCurrentMap()->GetMapSize().x) * Sheet::Tile_Size)
            - (viewSpace.width / 2), m_view->getCenter().y);
        context->m_wind->GetRenderWindow()->setView(*m_view);
    }

    if (viewSpace.top <= 0) {
        m_view->setCenter(m_view->getCenter().x, viewSpace.height / 2);
        context->m_wind->GetRenderWindow()->setView(*m_view);
    } else if (viewSpace.top + viewSpace.height > (m_stateManager->GetSharedContext()->m_world->GetCurrentMap()->
                   GetMapSize().y)
               * Sheet::Tile_Size) {
        m_view->setCenter(m_view->getCenter().x,
                          ((m_stateManager->GetSharedContext()->m_world->GetCurrentMap()->GetMapSize().y)
                           * Sheet::Tile_Size) - (viewSpace.height / 2));
        context->m_wind->GetRenderWindow()->setView(*m_view);
    }
    // After clamping, so a hit near a wall still shakes the camera.
    m_view->move(context->m_wind->GetFeedback().GetShakeOffset());
}

void State_Game::Move(EventDetails *i_details) {
    if (i_details->m_name == "Player_Moveleft") { m_moveLeft = true; } else if (
        i_details->m_name == "Player_Moveright") { m_moveRight = true; } else if (
        i_details->m_name == "Player_Moveup") { m_moveUp = true; } else if (i_details->m_name == "Player_Movedown") {
        m_moveDown = true;
    }

    Message msg2((MessageType) EntityMessage::Move);
    if (i_details->m_name == "Player_Moveleft") {
        msg2.m_int = (int) Direction::Left;
    } else if (i_details->m_name == "Player_Moveright") {
        msg2.m_int = (int) Direction::Right;
    } else if (i_details->m_name == "Player_Moveup") {
        msg2.m_int = (int) Direction::Up;
    } else if (i_details->m_name == "Player_Movedown") {
        msg2.m_int = (int) Direction::Down;
    }
    msg2.m_receiver = m_player;
    m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(msg2);
}

void State_Game::Stop(EventDetails *i_details) {
    C_Movable *mov = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_Movable>(
        m_player, Component::Movable);
    if (!mov) { return; } // same stale-id guard as UpdateCamera()
    if (i_details->m_name == "Player_StopMoveleft" || i_details->m_name == "Player_StopMoveright") {
        if (i_details->m_name == "Player_StopMoveleft") { m_moveLeft = false; } else { m_moveRight = false; }
        if (!m_moveLeft && !m_moveRight) {
            mov->SetVelocity(sf::Vector2f(0.f, mov->GetVelocity().y));
        }
    } else {
        if (i_details->m_name == "Player_StopMoveup") { m_moveUp = false; } else { m_moveDown = false; }
        if (!m_moveUp && !m_moveDown) {
            mov->SetVelocity(sf::Vector2f(mov->GetVelocity().x, 0.f));
        }
    }
}

//Виталий Скапчевский
void State_Game::UpdateMovementInput() {
    GAMELL_PROFILE_SCOPE("State_Game::UpdateMovementInput");
    if (m_player == -1) { return; }
    C_Movable *movable = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_Movable>(
        m_player, Component::Movable);
    if (!movable) { return; }
    float x = (m_moveRight ? 1.f : 0.f) - (m_moveLeft ? 1.f : 0.f);
    float y = (m_moveDown ? 1.f : 0.f) - (m_moveUp ? 1.f : 0.f);
    auto *ctx = m_stateManager->GetSharedContext();
    if (ctx->m_wind && ctx->m_wind->IsFocused()) {
        // A half-tilted stick walks at half speed.
        const sf::Vector2f stick = Gamepad::ReadMovement();
        x = std::clamp(x + stick.x, -1.f, 1.f);
        y = std::clamp(y + stick.y, -1.f, 1.f);
    }
    auto *state = ctx->m_entityManager->GetComponent<C_State>(
        m_player, Component::State);

    if (state && state->GetState() == EntityState::Idle &&
        (x != 0.f || y != 0.f)) {
        Message run(static_cast<MessageType>(EntityMessage::Switch_State));
        run.m_receiver = m_player;
        run.m_int = static_cast<int>(EntityState::Run);
        ctx->m_systemManager->GetMessageHandler()->Dispatch(run);
    }
    if (state && state->GetState() == EntityState::Idle_Crouch &&
        (x != 0.f || y != 0.f)) {
        Message run(static_cast<MessageType>(EntityMessage::Switch_State));
        run.m_receiver = m_player;
        run.m_int = static_cast<int>(EntityState::Run_Crouch);
        run.m_oldState = static_cast<int>(EntityState::Idle_Crouch);
        ctx->m_systemManager->GetMessageHandler()->Dispatch(run);
    }
    if (state && state->GetState() == EntityState::Targeting &&
        (x != 0.f || y != 0.f)) {
        Message run(static_cast<MessageType>(EntityMessage::Switch_State));
        run.m_receiver = m_player;
        run.m_int = static_cast<int>(state->GetOldState());
        run.m_oldState = static_cast<int>(EntityState::Targeting);
        ctx->m_systemManager->GetMessageHandler()->Dispatch(run);
    }
    if (state && state->GetState() == EntityState::Targeting_Run &&
        (x != 0.f || y != 0.f)) {
        Message run(static_cast<MessageType>(EntityMessage::Switch_State));
        run.m_receiver = m_player;
        run.m_int = static_cast<int>(EntityState::Targeting_Run);
        run.m_oldState = static_cast<int>(EntityState::Targeting);
        ctx->m_systemManager->GetMessageHandler()->Dispatch(run);
    }
    if (state && (state->GetState() == EntityState::Targeting_Run ||
                  state->GetState() == EntityState::Run || state->GetState()
                  == EntityState::Run_Crouch) &&
        x == 0.f && y == 0.f) {
        EntityState finalState = state->GetState();
        switch (finalState) {
            case EntityState::Targeting_Run: {
                finalState = EntityState::Targeting;
                break;
            }
            case EntityState::Run_Crouch: {
                finalState = EntityState::Idle_Crouch;
                break;
            }
            case EntityState::Run: {
                finalState = EntityState::Idle;
                break;
            }
            default:
                break;
        }
        Message msg(static_cast<MessageType>(EntityMessage::Switch_State));
        msg.m_receiver = m_player;
        msg.m_int = (int) finalState;
        ctx->m_systemManager->GetMessageHandler()->Dispatch(msg);
    }
    const float length = std::sqrt(x * x + y * y);
    if (length > 1.f) {
        x /= length;
        y /= length;
    }
    const sf::Vector2f speed = movable->GetSpeed();
    movable->SetAcceleration(sf::Vector2f(x * speed.x, y * speed.y));
}

void State_Game::TempAttack(EventDetails *i_details) {
    SharedContext *ctx = m_stateManager->GetSharedContext();
    C_State *state = ctx->m_entityManager->GetComponent<C_State>(m_player, Component::State);
    if (!state) { return; }
    EntityState entityState = state->GetState();
    switch (entityState) {
        case EntityState::Idle: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) state->GetState();
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m((MessageType) EntityMessage::Attack_Melee);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case EntityState::Idle_Crouch: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) state->GetState();
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m((MessageType) EntityMessage::Attack_Melee);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case EntityState::Run: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) state->GetState();
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m((MessageType) EntityMessage::Attack_Melee);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case EntityState::Run_Crouch: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) state->GetState();
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m((MessageType) EntityMessage::Attack_Melee);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case EntityState::Targeting: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) state->GetState();
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m((MessageType) EntityMessage::Attack_Gun);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case EntityState::Targeting_Run: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) state->GetState();
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m((MessageType) EntityMessage::Attack_Gun);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        case EntityState::Attack_Gun: {
            // Firing again during the firing animation: the weapon's own interval
            // paces the shots. The aiming state saved by the first shot is kept.
            Message m((MessageType) EntityMessage::Attack_Gun);
            m.m_sender = m_player;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m);
            break;
        }
        default:
            break;
    }
}

void State_Game::TempCrouch(EventDetails *i_details) {
    C_State *state = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_State>(
        m_player, Component::State);
    if (!state) { return; }
    if (state->GetState() == EntityState::Idle || state->GetState() == EntityState::Run) {
        Message m1((MessageType) EntityMessage::Save_PreviousState);
        m1.m_receiver = m_player;
        m1.m_oldState = (int) state->GetState();
        m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(m1);
        Message m((MessageType) EntityMessage::Switch_State);
        m.m_receiver = m_player;
        m.m_int = (int) EntityState::Idle_Crouch;
        m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(m);
    } else if (state->GetState() == EntityState::Run_Crouch || state->GetState() == EntityState::Idle_Crouch) {
        Message m2((MessageType) EntityMessage::Save_PreviousState);
        m2.m_receiver = m_player;
        m2.m_oldState = (int) state->GetState();
        m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(m2);
        Message m((MessageType) EntityMessage::Switch_State);
        m.m_receiver = m_player;
        m.m_int = (int) EntityState::Idle;
        m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(m);
    } else if (state->GetState() == EntityState::Targeting_Run || state->GetState() == EntityState::Targeting) {
        Message m2((MessageType) EntityMessage::Save_PreviousState);
        m2.m_receiver = m_player;
        m2.m_oldState = (int) state->GetState();
        m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(m2);
        Message m((MessageType) EntityMessage::Switch_State);
        m.m_receiver = m_player;
        m.m_int = (int) EntityState::Idle_Crouch;
        m_stateManager->GetSharedContext()->m_systemManager->GetMessageHandler()->Dispatch(m);
    }
}

void State_Game::TempTargeting(EventDetails *i_details) {
    C_State *state = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_State>(
        m_player, Component::State);
    if (!state) { return; }
    EntityState entityState = state->GetState();
    SharedContext *ctx = m_stateManager->GetSharedContext();
    switch (entityState) {
        case EntityState::Run: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) EntityState::Targeting;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m2((MessageType) EntityMessage::Switch_State);
            m2.m_receiver = m_player;
            m2.m_int = (int) EntityState::Targeting_Run;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m2);
            break;
        }
        case EntityState::Idle: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) EntityState::Idle;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m2((MessageType) EntityMessage::Switch_State);
            m2.m_receiver = m_player;
            m2.m_int = (int) EntityState::Targeting;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m2);
            break;
        }
        case EntityState::Idle_Crouch: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) EntityState::Idle_Crouch;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m2((MessageType) EntityMessage::Switch_State);
            m2.m_receiver = m_player;
            m2.m_int = (int) EntityState::Targeting;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m2);
            break;;
        }
        case EntityState::Run_Crouch: {
            Message m1((MessageType) EntityMessage::Save_PreviousState);
            m1.m_receiver = m_player;
            m1.m_oldState = (int) EntityState::Idle_Crouch;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m1);
            Message m2((MessageType) EntityMessage::Switch_State);
            m2.m_receiver = m_player;
            m2.m_int = (int) EntityState::Targeting_Run;
            ctx->m_systemManager->GetMessageHandler()->Dispatch(m2);
            break;
        }
        case EntityState::Targeting:
        case EntityState::Targeting_Run: {
            const bool moving =
                    (m_moveLeft != m_moveRight) ||
                    (m_moveUp != m_moveDown);

            Message msg((MessageType) EntityMessage::Switch_State);
            msg.m_receiver = m_player;
            msg.m_int = static_cast<int>(
                moving ? EntityState::Run : EntityState::Idle);
            ctx->m_systemManager->GetMessageHandler()->Dispatch(msg);
            break;
        }
        default:
            break;
    }
}

namespace {
    // Written as \\u escapes so every compiler reads them the same.
    constexpr char ReloadLabel[] = u8"\u041F\u0415\u0420\u0415\u0417\u0410\u0420\u042F\u0414\u041A\u0410";
    constexpr char EmptyLabel[] = u8"\u041F\u0423\u0421\u0422\u041E";
    constexpr char Infinity[] = u8"\u221E";

    sf::String Utf8(const char *i_text) {
        return sf::String::fromUtf8(i_text, i_text + std::strlen(i_text));
    }

    std::string KeyOf(const EventManager &i_events, const std::string &i_binding);

    void Quad(sf::VertexArray &o_vertices, sf::FloatRect i_rect, sf::Color i_color) {
        const sf::Vector2f a(i_rect.left, i_rect.top), b(i_rect.left + i_rect.width, i_rect.top),
                c(i_rect.left + i_rect.width, i_rect.top + i_rect.height), d(i_rect.left, i_rect.top + i_rect.height);
        for (const sf::Vector2f &v: {a, b, c, a, c, d}) { o_vertices.append(sf::Vertex(v, i_color)); }
    }
}

void State_Game::DrawOverlay() {
    GAMELL_PROFILE_SCOPE("State_Game::DrawOverlay");
    GAMELL_PROFILE_GPU("GPU / HUD");
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context->m_wind || m_player == -1) { return; }
    if (!m_hudFont && context->m_fontManager && context->m_fontManager->RequireResource("Main")) {
        m_hudFont = context->m_fontManager->GetResource("Main");
        m_hudText.setFont(*m_hudFont);
        for (auto &label : m_hudLabels) { label.setFont(*m_hudFont); }
    }
    sf::RenderWindow *window = context->m_wind->GetRenderWindow();
    if (auto *weapons = context->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        S_Weapon::HudInfo info;
        {
            GAMELL_PROFILE_SCOPE("Overlay / weapon lookup");
            info = weapons->GetHudInfo(m_player);
        }
        DrawReticle(*window, *context->m_wind, info);
        DrawWeaponHud(*window, *context->m_wind, *weapons, info);
    }
#ifdef GAMELL_ENABLE_3D
    // Opt in from the launch script without taking over an existing key binding.
    if (m_hudFont && std::getenv("GAMELL_3D_OVERLAY")) {
        const auto *model = context->m_entityManager->GetComponent<C_Model3D>(m_player, Component::Model3D);
        auto *renderer = context->m_systemManager->GetSystem<S_Renderer>(System::Renderer);
        const auto *animation = context->m_systemManager->GetSystem<S_Model3DAnimation>(System::Model3DAnimation);
        static sf::Clock overlayClock;
        const float ms = overlayClock.restart().asMicroseconds() / 1000.f;
        std::ostringstream line;
        line << std::fixed << std::setprecision(2);
        const auto &stats = renderer->ModelStats();
        line << "ID " << m_player << "  " << (model ? model->appearance : "2D") << "  " << (model ? model->file : "")
             << "  GLB " << (model && model->pose ? "loaded" : "missing")
             << "  Visible 3D: " << renderer->visibleModels;
        if (model && model->pose) {
            const auto &pose = *model->pose;
            auto clip = [&](int index) {
                return index >= 0 ? pose.asset->clips[index].name : std::string("-");
            };
            std::size_t joints = 0;
            for (const auto &skin : pose.asset->skins) joints += skin.joints.size();
            if (joints == 0) {
                for (const auto &node : pose.asset->nodes)
                    if (!node.name.empty() && node.name.rfind("part", 0) != 0) ++joints;
            }
            line << "\nBase: " << clip(pose.base.clip) << "  Upper: " << clip(pose.upper.clip)
                 << "  Bones: " << joints << "  Primitives: " << pose.asset->parts.size()
                 << "  3D calls: " << stats.calls;
        }
        line << "\nFPS: " << (ms > 0.f ? 1000.f / ms : 0.f) << "  Frame: " << ms
             << " ms  Anim: " << animation->updateMs << " ms  3D: " << renderer->modelRenderMs << " ms";
        line << "\nGL " << stats.device << "  FBO: " << stats.framebuffer << "  Shader: " << stats.shaderStatus;
        static sf::Clock report;
        if (report.getElapsedTime().asSeconds() >= 3.f) {
            std::cout << "[3D] " << line.str() << std::endl;
            report.restart();
        }
        if (model && !model->fallbackReason.empty()) line << "\nFallback: " << model->fallbackReason;
        sf::Text text(line.str(), *m_hudFont, 16);
        text.setPosition(12.f, 72.f);
        text.setOutlineColor(sf::Color::Black);
        text.setOutlineThickness(2.f);
        window->draw(text);
    }
#endif
    DrawControlsLegend(*window, *context->m_wind);
    DrawMessage(*window, *context->m_wind);
}

void State_Game::DrawReticle(sf::RenderWindow &i_window, Window &i_wind, const S_Weapon::HudInfo &info) {
    GAMELL_PROFILE_SCOPE("Overlay / reticle");
    SharedContext *context = m_stateManager->GetSharedContext();
    auto *entities = context->m_entityManager;
    auto *weapon = entities->GetComponent<C_Weapon>(m_player, Component::Weapon);
    auto *state = entities->GetComponent<C_State>(m_player, Component::State);
    auto *position = entities->GetComponent<C_Position>(m_player, Component::Position);
    if (!weapon || !state || !position || !weapon->GetWeaponEquiped()) { return; }
    const EntityState current = state->GetState();
    if (current != EntityState::Targeting && current != EntityState::Targeting_Run &&
        current != EntityState::Attack_Gun) { return; }

    const sf::RectangleShape *aim = weapon->GetAim();
    const sf::Vector2f aimWorld = aim->getTransform().transformPoint(aim->getSize() * 0.5f);
    // The gap is the real spread cone at the aimed distance, so the reticle opens
    // up while moving and tightens when standing still.
    const sf::Vector2f toAim = aimWorld - position->GetPosition();
    const float distance = std::sqrt(toAim.x * toAim.x + toAim.y * toAim.y);
    const float gapWorld = std::max(1.5f, distance * std::tan(info.m_spread * 0.5f * 3.14159265f / 180.f));
    sf::View *view = i_wind.GetGameView();
    const sf::Vector2f centre(i_window.mapCoordsToPixel(aimWorld, *view));
    const sf::Vector2f edge(i_window.mapCoordsToPixel(aimWorld + sf::Vector2f(gapWorld, 0.f), *view));
    const float gap = std::max(4.f, edge.x - centre.x);
    const float scale = std::max(1.f, static_cast<float>(i_window.getSize().y) / 1080.f);
    const float length = 9.f * scale, thickness = 2.f * scale;
    const sf::Color ink(232, 226, 210, 230), shadow(0, 0, 0, 150);

    m_hudShapes.clear();
    for (const auto &[color, offset]: {std::pair<sf::Color, float>{shadow, 1.5f * scale}, {ink, 0.f}}) {
        const sf::Vector2f c = centre + sf::Vector2f(offset, offset);
        Quad(m_hudShapes, {c.x + gap, c.y - thickness / 2, length, thickness}, color);
        Quad(m_hudShapes, {c.x - gap - length, c.y - thickness / 2, length, thickness}, color);
        Quad(m_hudShapes, {c.x - thickness / 2, c.y + gap, thickness, length}, color);
        Quad(m_hudShapes, {c.x - thickness / 2, c.y - gap - length, thickness, length}, color);
        Quad(m_hudShapes, {c.x - thickness / 2, c.y - thickness / 2, thickness, thickness}, color);
    }
    // Reloading: a thin bar under the reticle fills up.
    if (info.m_reloadProgress >= 0.f) {
        const float width = 2.f * (gap + length);
        Quad(m_hudShapes, {centre.x - width / 2, centre.y + gap + length + 6.f * scale, width, 3.f * scale},
             sf::Color(0, 0, 0, 160));
        Quad(m_hudShapes, {centre.x - width / 2, centre.y + gap + length + 6.f * scale, width * info.m_reloadProgress,
                           3.f * scale}, sf::Color(193, 78, 45, 240));
    }
    i_window.setView(*i_wind.GetUIView());
    i_window.draw(m_hudShapes);
    GAMELL_PROFILE_COUNT(hudDraws, 1);
}

void State_Game::DrawWeaponHud(sf::RenderWindow &i_window, Window &i_wind,
                               S_Weapon &weapons, const S_Weapon::HudInfo &info) {
    GAMELL_PROFILE_SCOPE("Overlay / weapon HUD");
    if (!m_hudFont || !info.m_valid) { return; }
    std::string grenadeName;
    int grenades;
    {
        GAMELL_PROFILE_SCOPE("Overlay / grenade lookup");
        grenades = weapons.GrenadeCount(&grenadeName);
    }
    const bool reloading = info.m_reloadProgress >= 0.f;
    const sf::Vector2f size(i_window.getSize());
    const float scale = size.y / 1080.f;
    const sf::Vector2f corner(size.x - 48.f * scale, size.y - 44.f * scale);
    const sf::Color text(228, 221, 201), dim(199, 194, 177, 200), accent(193, 78, 45);
    const bool low = info.m_rounds <= std::max(1, info.m_magazine / 4);
    i_window.setView(*i_wind.GetUIView());

    if (!m_labelInfo.m_valid || m_labelSize != i_window.getSize() || info.m_name != m_labelInfo.m_name ||
        info.m_rounds != m_labelInfo.m_rounds || info.m_magazine != m_labelInfo.m_magazine ||
        info.m_reserve != m_labelInfo.m_reserve || reloading != (m_labelInfo.m_reloadProgress >= 0.f) ||
        grenades != m_grenadeCount || grenadeName != m_grenadeLabel) {
        GAMELL_PROFILE_SCOPE("Overlay / weapon layout");
        GAMELL_PROFILE_COUNT(hudRebuilds, 1);
        // Rounds in the magazine, large; the reserve beside it.
        m_hudLabels[0].setString(info.m_reserve < 0 ? Utf8(Infinity) : sf::String(std::to_string(info.m_reserve)));
        m_hudLabels[0].setCharacterSize(static_cast<unsigned int>(30 * scale));
        m_hudLabels[0].setFillColor(dim);
        sf::FloatRect bounds = m_hudLabels[0].getLocalBounds();
        m_hudLabels[0].setOrigin(bounds.left + bounds.width, bounds.top + bounds.height);
        m_hudLabels[0].setPosition(corner);
        const float reserveLeft = corner.x - bounds.width;

        m_hudLabels[1].setString(std::to_string(info.m_rounds) + " /");
        m_hudLabels[1].setCharacterSize(static_cast<unsigned int>(52 * scale));
        m_hudLabels[1].setFillColor(info.m_rounds == 0 || low ? accent : text);
        bounds = m_hudLabels[1].getLocalBounds();
        m_hudLabels[1].setOrigin(bounds.left + bounds.width, bounds.top + bounds.height);
        m_hudLabels[1].setPosition(reserveLeft - 12.f * scale, corner.y);
        const float roundsTop = corner.y - bounds.height;

        // Weapon name, or the reload / empty state, above.
        m_hudLabels[2].setString(reloading ? Utf8(ReloadLabel)
                                      : (info.m_rounds == 0 && info.m_reserve == 0 ? Utf8(EmptyLabel)
                                                                                   : sf::String::fromUtf8(info.m_name.begin(), info.m_name.end())));
        m_hudLabels[2].setCharacterSize(static_cast<unsigned int>(22 * scale));
        m_hudLabels[2].setFillColor(reloading || info.m_rounds == 0 ? accent : dim);
        bounds = m_hudLabels[2].getLocalBounds();
        m_hudLabels[2].setOrigin(bounds.left + bounds.width, bounds.top + bounds.height);
        m_hudLabels[2].setPosition(corner.x, roundsTop - 14.f * scale);

        // Grenades carried, above the weapon block.
        float blockTop = roundsTop - 14.f * scale - bounds.height;
        if (grenades > 0) {
            m_hudLabels[3].setString(sf::String::fromUtf8(grenadeName.begin(), grenadeName.end()) + "  x" + std::to_string(grenades));
            m_hudLabels[3].setCharacterSize(static_cast<unsigned int>(20 * scale));
            m_hudLabels[3].setFillColor(dim);
            const sf::FloatRect line = m_hudLabels[3].getLocalBounds();
            m_hudLabels[3].setOrigin(line.left + line.width, line.top + line.height);
            m_hudLabels[3].setPosition(corner.x, blockTop - 24.f * scale);
            blockTop -= line.height + 18.f * scale;
        }

        m_labelSize = i_window.getSize();
        m_labelInfo = info;
        m_grenadeLabel = std::move(grenadeName);
        m_grenadeCount = grenades;
        m_barTop = blockTop - 12.f * scale;
    }
    {
        GAMELL_PROFILE_SCOPE("Overlay / draw weapon text");
        for (int n = 0; n < (grenades > 0 ? 4 : 3); ++n) {
            i_window.draw(m_hudLabels[n]);
            GAMELL_PROFILE_COUNT(hudDraws, 1);
        }
    }
    GAMELL_PROFILE_SCOPE("Overlay / ammo bar");
    // Accent bar like the main menu's selection; doubles as the reload progress.
    m_hudShapes.clear();
    const float barTop = m_barTop;
    const float barWidth = 180.f * scale;
    Quad(m_hudShapes, {corner.x - barWidth, barTop, barWidth, 3.f * scale}, sf::Color(255, 255, 255, 40));
    Quad(m_hudShapes, {corner.x - barWidth, barTop,
                       barWidth * (reloading ? info.m_reloadProgress
                                             : static_cast<float>(info.m_rounds) / std::max(1, info.m_magazine)),
                       3.f * scale}, accent);
    i_window.draw(m_hudShapes);
    GAMELL_PROFILE_COUNT(hudDraws, 1);
}

bool State_Game::IsAiming() {
    auto *state = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_State>(m_player, Component::State);
    if (!state) { return false; }
    const EntityState current = state->GetState();
    return current == EntityState::Targeting || current == EntityState::Targeting_Run ||
           current == EntityState::Attack_Gun;
}

void State_Game::Fire(EventDetails *i_details) {
    TempAttack(i_details);
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        weapons->SetTriggerHeld(m_player, true);
    }
}

void State_Game::FireStop(EventDetails *) {
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        weapons->SetTriggerHeld(m_player, false);
    }
}

void State_Game::Reload(EventDetails *) {
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        weapons->StartReload(m_player);
    }
}

void State_Game::NextWeapon(EventDetails *) {
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        weapons->CycleWeapon(m_player, 1);
    }
}

void State_Game::WeaponWheel(EventDetails *i_details) {
    if (!i_details || i_details->mouseWheelDelta == 0) { return; }
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        weapons->CycleWeapon(m_player, i_details->mouseWheelDelta < 0 ? 1 : -1);
    }
}

void State_Game::WeaponSlot(EventDetails *i_details) {
    auto * state = m_stateManager->GetSharedContext()->m_entityManager->
    GetComponent<C_State>(m_player, Component::State);
    if (!state){return ;}
    if (state->GetState() == EntityState::Reload){return;}
    if (!i_details || i_details->m_name.size() < 1) { return; }
    const char last = i_details->m_name.back();
    if (last < '1' || last > '9') { return; }
    if (last == '4') {                     // 4 throws a grenade
        ThrowGrenade(i_details);
        return;
    }
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        std::string name;
        if (weapons->SelectWeaponSlot(m_player, static_cast<std::size_t>(last - '1'), &name)) {
            m_messageTime = 0.f;
        } else if (!name.empty()) {
            ShowMessage(Utf8(u8"\u041D\u0435\u0442 \u043E\u0440\u0443\u0436\u0438\u044F: ") + sf::String::fromUtf8(name.begin(), name.end()));
        }
    }
}

void State_Game::GiveTestKit(EventDetails *) {
    SharedContext *context = m_stateManager->GetSharedContext();
    if (!context->m_itemManager || !context->m_inventoryManager) { return; }
    for (const auto &[item, amount]: std::vector<std::pair<const char *, int> >{
             {"WeaponDefault", 1}, {"Shotgun", 1}, {"SMG", 1}, {"Shells", 24}, {"Ammo9mm", 90}, {"Grenade", 6}}) {
        const Items::ItemId id = context->m_itemManager->GetIdByStringId(item);
        if (id == Items::INVALID_ITEM_ID) { continue; }
        // Weapons only once; ammunition and grenades top up.
        const Items::ItemDef *def = context->m_itemManager->GetItemDef(id);
        if (def && def->m_category == Items::ItemCategory::Weapon && context->m_inventoryManager->HasItem(id)) { continue; }
        context->m_inventoryManager->AddItem(id, amount);
    }
    ShowMessage(Utf8(u8"\u0422\u0435\u0441\u0442\u043E\u0432\u044B\u0439 \u043D\u0430\u0431\u043E\u0440: \u0432\u0441\u0451 \u043E\u0440\u0443\u0436\u0438\u0435, \u043F\u0430\u0442\u0440\u043E\u043D\u044B \u0438 \u0433\u0440\u0430\u043D\u0430\u0442\u044B (1\u20133 \u2014 \u043E\u0440\u0443\u0436\u0438\u0435, 4 \u0438\u043B\u0438 G \u2014 \u0433\u0440\u0430\u043D\u0430\u0442\u0430)"));
}

void State_Game::ShowMessage(const sf::String &i_text) {
    m_message = i_text;
    m_messageTime = 2.5f;
}

void State_Game::DrawMessage(sf::RenderWindow &i_window, Window &i_wind) {
    GAMELL_PROFILE_SCOPE("Overlay / message");
    if (m_messageTime <= 0.f || !m_hudFont || m_message.isEmpty()) { return; }
    const sf::Vector2f size(i_window.getSize());
    const float scale = size.y / 1080.f;
    i_window.setView(*i_wind.GetUIView());
    m_hudText.setString(m_message);
    m_hudText.setCharacterSize(static_cast<unsigned int>(28 * scale));
    const float alpha = std::min(1.f, m_messageTime / 0.4f);
    m_hudText.setFillColor(sf::Color(228, 221, 201, static_cast<sf::Uint8>(235 * alpha)));
    m_hudText.setOutlineColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(200 * alpha)));
    m_hudText.setOutlineThickness(2.f * scale);
    const sf::FloatRect bounds = m_hudText.getLocalBounds();
    m_hudText.setOrigin(bounds.left + bounds.width * 0.5f, 0.f);
    const sf::Vector2f centre = i_window.mapPixelToCoords(sf::Vector2i(int(size.x * 0.5f), int(size.y * 0.72f)),
                                                         *i_wind.GetUIView());
    m_hudText.setPosition(centre);
    i_window.draw(m_hudText);
    GAMELL_PROFILE_COUNT(hudDraws, 1);
}

void State_Game::AimHold(EventDetails *i_details) {
    if (!IsAiming()) { TempTargeting(i_details); }
}

void State_Game::AimRelease(EventDetails *i_details) {
    FireStop(i_details);
    auto *state = m_stateManager->GetSharedContext()->m_entityManager->GetComponent<C_State>(m_player, Component::State);
    if (state && (state->GetState() == EntityState::Targeting || state->GetState() == EntityState::Targeting_Run)) {
        TempTargeting(i_details);
    }
}

void State_Game::ThrowGrenade(EventDetails *) {
    if (auto *weapons = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Weapon>(System::Weapon)) {
        if (weapons->GrenadeCount() <= 0) {
            ShowMessage(Utf8(u8"\u041D\u0435\u0442 \u0433\u0440\u0430\u043D\u0430\u0442 \u2014 \u043D\u0430\u0439\u0434\u0438\u0442\u0435 \u0438\u0445 \u0438\u043B\u0438 \u043D\u0430\u0436\u043C\u0438\u0442\u0435 ") +
                        sf::String(KeyOf(*m_stateManager->GetSharedContext()->m_eventManager, "Game_TestKit")) + Utf8(u8" (\u0442\u0435\u0441\u0442\u043E\u0432\u044B\u0439 \u043D\u0430\u0431\u043E\u0440)"));
            return;
        }
        weapons->ThrowGrenade(m_player);
    }
}

void State_Game::ToggleFlashlight(EventDetails *) {
    if (auto *lighting = m_stateManager->GetSharedContext()->m_systemManager->GetSystem<S_Lighting>(System::Lighting)) {
        lighting->SetFlashlight(!lighting->IsFlashlightOn());
    }
}

void State_Game::ToggleControls(EventDetails *) {
    m_showControls = !m_showControls;
    m_controlsHint = 0.f;
}

namespace {
    struct LegendRow {
        const char *m_action;
        const char *m_keyboard; // bindings separated by '|'; move, wheel and slots are special
        const char *m_pad;
    };
    const LegendRow LegendRows[] = {
        {u8"\u0414\u0432\u0438\u0436\u0435\u043D\u0438\u0435", "move", "@stick"},
        {u8"\u041E\u0433\u043E\u043D\u044C / \u0443\u0434\u0430\u0440 (\u0443\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0442\u044C \u2014 \u043E\u0447\u0435\u0440\u0435\u0434\u044C)", "Game_Fire|Game_FireKey", "Pad_Attack"},
        {u8"\u041F\u0440\u0438\u0446\u0435\u043B\u0438\u0442\u044C\u0441\u044F (\u0443\u0434\u0435\u0440\u0436\u0438\u0432\u0430\u0442\u044C / \u043F\u0435\u0440\u0435\u043A\u043B\u044E\u0447\u0438\u0442\u044C)", "Game_AimHold|Key_T", "Pad_Aim"},
        {u8"\u041F\u0435\u0440\u0435\u0437\u0430\u0440\u044F\u0434\u043A\u0430", "Game_Reload", "Pad_Reload"},
        {u8"\u0411\u0440\u043E\u0441\u0438\u0442\u044C \u0433\u0440\u0430\u043D\u0430\u0442\u0443", "Game_Throw|Game_Weapon4", "Pad_Throw"},
        {u8"\u0421\u043C\u0435\u043D\u0438\u0442\u044C \u043E\u0440\u0443\u0436\u0438\u0435", "Game_NextWeapon|wheel|slots", "Pad_NextWeapon"},
        {u8"\u041F\u0440\u0438\u0441\u0435\u0441\u0442\u044C", "Key_LeftControl", "Pad_Crouch"},
        {u8"\u0412\u0437\u0430\u0438\u043C\u043E\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435", "Key_E", "Pad_Interact"},
        {u8"\u0424\u043E\u043D\u0430\u0440\u0438\u043A", "Game_Flashlight", "Pad_Flashlight"},
        {u8"\u041F\u0430\u0443\u0437\u0430", "Key_P", "Pad_Pause"},
        {u8"\u0422\u0435\u0441\u0442\u043E\u0432\u044B\u0439 \u043D\u0430\u0431\u043E\u0440: \u0432\u0441\u0451 \u043E\u0440\u0443\u0436\u0438\u0435 \u0438 \u0433\u0440\u0430\u043D\u0430\u0442\u044B", "Game_TestKit", ""},
        {u8"\u042D\u0442\u043E \u043C\u0435\u043D\u044E", "Game_Controls", ""}
    };
    constexpr char LegendTitle[] = u8"\u0423\u041F\u0420\u0410\u0412\u041B\u0415\u041D\u0418\u0415";
    constexpr char LegendKeyboard[] = u8"\u041A\u043B\u0430\u0432\u0438\u0430\u0442\u0443\u0440\u0430 \u0438 \u043C\u044B\u0448\u044C";
    constexpr char LegendPad[] = u8"\u0413\u0435\u0439\u043C\u043F\u0430\u0434";
    constexpr char LegendStick[] = u8"\u041B\u0435\u0432\u044B\u0439 \u0441\u0442\u0438\u043A";
    constexpr char LegendWheel[] = u8"\u043A\u043E\u043B\u0435\u0441\u043E";
    constexpr char LegendHint[] = u8" \u2014 \u0443\u043F\u0440\u0430\u0432\u043B\u0435\u043D\u0438\u0435";
    constexpr char LegendFooter[] = u8"\u0418\u0437\u043C\u0435\u043D\u0438\u0442\u044C \u043A\u043B\u0430\u0432\u0438\u0448\u0438: \u041D\u0430\u0441\u0442\u0440\u043E\u0439\u043A\u0438 \u2192 \u0423\u043F\u0440\u0430\u0432\u043B\u0435\u043D\u0438\u0435 \u0432 \u0433\u043B\u0430\u0432\u043D\u043E\u043C \u043C\u0435\u043D\u044E";

    std::string KeyOf(const EventManager &i_events, const std::string &i_binding) {
        const Binding *binding = i_events.FindBinding(i_binding);
        if (!binding || binding->m_events.empty()) { return "-"; }
        const auto &event = binding->m_events.front();
        return InputNames::DisplayName(InputNames::DeviceOfEvent(static_cast<int>(event.first)), event.second.m_code);
    }

    sf::String KeysFor(const EventManager &i_events, const std::string &i_spec) {
        if (i_spec == "move") {
            return KeyOf(i_events, "Player_Moveup") + " " + KeyOf(i_events, "Player_Moveleft") + " " +
                   KeyOf(i_events, "Player_Movedown") + " " + KeyOf(i_events, "Player_Moveright");
        }
        if (i_spec == "@stick") { return Utf8(LegendStick); }
        sf::String result;
        std::stringstream parts(i_spec);
        std::string part;
        while (std::getline(parts, part, '|')) {
            if (!result.isEmpty()) { result += " / "; }
            if (part == "wheel") { result += Utf8(LegendWheel); }
            else if (part == "slots") {
                result += KeyOf(i_events, "Game_Weapon1") + "-" + KeyOf(i_events, "Game_Weapon3");
            } else { result += KeyOf(i_events, part); }
        }
        return result;
    }
}

void State_Game::DrawControlsLegend(sf::RenderWindow &i_window, Window &i_wind) {
    GAMELL_PROFILE_SCOPE("Overlay / controls");
    if (!m_hudFont) { return; }
    EventManager *events = m_stateManager->GetSharedContext()->m_eventManager;
    const sf::Vector2f size(i_window.getSize());
    const float scale = size.y / 1080.f;
    const sf::Color text(228, 221, 201), dim(199, 194, 177, 210), accent(193, 78, 45);
    i_window.setView(*i_wind.GetUIView());
    if (!m_showControls) {
        if (m_controlsHint <= 0.f) { return; }
        GAMELL_PROFILE_SCOPE("Overlay / controls hint");
        const auto key = KeyOf(*events, "Game_Controls");
        if (key != m_hintKey || m_hudLabels[4].getString().isEmpty()) {
            m_hintKey = key;
            m_hudLabels[4].setString(sf::String(key) + Utf8(LegendHint));
            GAMELL_PROFILE_COUNT(hudRebuilds, 1);
        }
        m_hudLabels[4].setCharacterSize(static_cast<unsigned int>(22 * scale));
        m_hudLabels[4].setFillColor(sf::Color(dim.r, dim.g, dim.b, static_cast<sf::Uint8>(std::min(1.f, m_controlsHint) * 200)));
        m_hudLabels[4].setOrigin(0.f, 0.f);
        m_hudLabels[4].setPosition(40.f * scale, 36.f * scale);
        i_window.draw(m_hudLabels[4]);
        GAMELL_PROFILE_COUNT(hudDraws, 1);
        return;
    }
    const float left = 60.f * scale, top = 60.f * scale, rowHeight = 40.f * scale;
    const float actionWidth = 560.f * scale, keyWidth = 380.f * scale, padWidth = 220.f * scale;
    const float height = rowHeight * (static_cast<float>(std::size(LegendRows)) + 3.2f);
    m_hudShapes.clear();
    Quad(m_hudShapes, {left - 24.f * scale, top - 24.f * scale, actionWidth + keyWidth + padWidth + 48.f * scale, height},
         sf::Color(6, 10, 14, 215));
    Quad(m_hudShapes, {left - 24.f * scale, top - 24.f * scale, 6.f * scale, height}, accent);
    i_window.draw(m_hudShapes);
    GAMELL_PROFILE_COUNT(hudDraws, 1);
    GAMELL_PROFILE_SCOPE("Overlay / expanded legend");
    std::size_t next = 0;
    const auto put = [&](const sf::String &label, float x, float y, unsigned sizePx, sf::Color color) {
        if (next == m_legendLabels.size()) { m_legendLabels.emplace_back(); }
        auto &line = m_legendLabels[next++];
        line.setFont(*m_hudFont);
        line.setString(label);
        line.setCharacterSize(static_cast<unsigned>(sizePx * scale));
        line.setFillColor(color);
        line.setPosition(x, y);
        i_window.draw(line);
        GAMELL_PROFILE_COUNT(hudDraws, 1);
    };
    put(Utf8(LegendTitle), left, top, 34, text);
    float y = top + rowHeight * 1.4f;
    put(Utf8(LegendKeyboard), left + actionWidth, y, 20, dim);
    put(Utf8(LegendPad), left + actionWidth + keyWidth, y, 20, dim);
    y += rowHeight * 0.8f;
    for (const LegendRow &row: LegendRows) {
        put(Utf8(row.m_action), left, y, 24, text);
        put(KeysFor(*events, row.m_keyboard), left + actionWidth, y, 24, text);
        if (*row.m_pad) { put(KeysFor(*events, row.m_pad), left + actionWidth + keyWidth, y, 24, dim); }
        y += rowHeight;
    }
    put(Utf8(LegendFooter), left, y + rowHeight * 0.3f, 18, dim);
}
