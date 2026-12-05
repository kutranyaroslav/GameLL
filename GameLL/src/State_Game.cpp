#include "State_Game.h"
#include "Gamepad.h"
#include <algorithm>
#include "S_Movement.h"
#include "S_NPC.h"
#include "S_HP.h"
#include "S_Collision.h"
#include "C_SpriteSheet.h"
#include "C_State.h"
#include "C_Movable.h"
#include "C_Weapon.h"
#include "GUI_Manager.h"
#include "C_Inventory.h"
#include "World.h"
#include <cmath>

#include "C_Weapon.h"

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
    evMgr->AddCallback(StateType::Game, "Key_R", &State_Game::TempAttack, this);
    evMgr->AddCallback(StateType::Game, "Key_LeftControl", &State_Game::TempCrouch, this);
    evMgr->AddCallback(StateType::Game, "Key_T", &State_Game::TempTargeting, this);
    // Game controller: the left stick moves (UpdateMovementInput), buttons as in binding_config.cfg.
    evMgr->AddCallback(StateType::Game, "Pad_Attack", &State_Game::TempAttack, this);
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
    evMgr->RemoveCallback(StateType::Game, "Key_R");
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
}

void State_Game::Update(const sf::Time &i_time) {
    SharedContext *context = m_stateManager->GetSharedContext();
    UpdateCamera();
    UpdateMovementInput();
    context->m_systemManager->Update(i_time.asSeconds());
    EntityManagerNew *entities = m_stateManager->GetSharedContext()->m_entityManager;
}

void State_Game::Draw() {
    SharedContext *ctx = m_stateManager->GetSharedContext();
    sf::RenderTexture *scene = ctx->m_wind->GetSceneTexture();
    scene->setView(*m_view);
    // Built once per frame, after the view is set, because the lights are
    // placed in world coordinates.
    ctx->m_systemManager->DrawLighting(ctx->m_wind);
    // Into the scene, so the bright pass can pick the particles up.
    ctx->m_systemManager->DrawParticles(ctx->m_wind);
    for (unsigned int i = 0; i < Sheet::Num_Layers; ++i) {
        ctx->m_world->Draw(*scene, scene->getView(), i); // Map::Draw уже берёт RenderTarget&, тут менять не надо
        ctx->m_systemManager->Draw(ctx->m_wind, i);
    }
}

void State_Game::Activate() {
    // just for the test delete after
    World *world = m_stateManager->GetSharedContext()->m_world;

    if (!world->GetCurrentMap()) {
        const std::string targetMap = "MAP1";

        if (!world->HasMap(targetMap)) {
            world->AddMap(targetMap);
        }

        world->AddConfiguredTilesets(targetMap, true);
        world->LoadMap(targetMap);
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
