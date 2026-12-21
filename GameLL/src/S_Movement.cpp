#include "dev/Profiler.h"
#include "S_Movement.h"
#include "Map.h"
#include "C_Weapon.h"
#include "C_State.h"

S_Movement::S_Movement(SystemManager *i_systemMgr) : S_Base(System::Movement, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::Position);
    req.turnOnBit((unsigned int) Component::Movable);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::IsMoving, this);
    m_gameMap = nullptr;
}

void S_Movement::Update(float i_dT) {
    if (!m_gameMap) { return; }
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (auto &entity: m_entities) {
        C_Position *position = entities->GetComponent<C_Position>(entity, Component::Position);
        C_Movable *movable = entities->GetComponent<C_Movable>(entity, Component::Movable);
        auto *state = entities->GetComponent<C_State>(entity, Component::State);

        if (state && state->GetState() == EntityState::Attack_Melee) {
            movable->SetVelocity({0.f, 0.f});
            movable->SetAcceleration({0.f, 0.f});
            continue;
        } else if (state && state->GetState() == EntityState::Attack_Gun) {
            movable->SetVelocity({0.f, 0.f});
            movable->SetAcceleration({0.f, 0.f});
            continue;
        }else if (state && state->GetState() == EntityState::Reload) {
            movable->SetVelocity({0.f, 0.f});
            movable->SetAcceleration({0.f,0.f});
            continue;
        }
        const sf::Vector2f input = movable->GetAcceleration();

        if (input.x != 0.f || input.y != 0.f) {
            Direction facing;

            if (input.y < 0.f) {
                facing = Direction::Up;
                if (input.x < 0.f) facing = Direction::LeftUp;
                if (input.x > 0.f) facing = Direction::RightUp;
            } else if (input.y > 0.f) {
                facing = Direction::Down;
                if (input.x < 0.f) facing = Direction::LeftDown;
                if (input.x > 0.f) facing = Direction::RightDown;
            } else {
                facing = input.x < 0.f ? Direction::Left : Direction::Right;
            }


            SetDirection(entity, facing);
        }
        //for targeting
        C_Weapon *weapon = m_systemMgr->GetEntityManager()->
                GetComponent<C_Weapon>(entity, Component::Weapon);
        if (!weapon) { continue; }
        if (state && (state->GetState() == EntityState::Targeting ||
                      state->GetState() == EntityState::Targeting_Run)) {
            Direction dir = weapon->GetAttackDir(position->GetPosition(),
                                                 weapon->GetAim()->getPosition(), movable->GetDirection());
            SetDirection(entity, dir);
        }


        MovementStep(i_dT, movable, position);
        position->MoveBy(sf::Vector2f((movable->GetVelocity().x * i_dT), (movable->GetVelocity().y * i_dT)));
    }
}

void S_Movement::MovementStep(float i_dT, C_Movable *i_movable, C_Position *i_pos) {
    sf::Vector2f f_coefficient = GetTileFriction(i_pos->getElevation(),
                                                 floor(i_pos->GetPosition().x / Sheet::Tile_Size),
                                                 floor(i_pos->GetPosition().y / Sheet::Tile_Size));
    sf::Vector2f friction(i_movable->GetSpeed().x * f_coefficient.x, i_movable->GetSpeed().y * f_coefficient.y);
    i_movable->AddVelocity(i_movable->GetAcceleration() * i_dT);
    i_movable->SetAcceleration(sf::Vector2f(0.f, 0.f));
    i_movable->ApplyFriction(friction * i_dT);
    float magnitude = sqrt(
        (i_movable->GetVelocity().x * i_movable->GetVelocity().x) + (
            i_movable->GetVelocity().y * i_movable->GetVelocity().y)
    );
    if (magnitude <= i_movable->GetMaxVelocity()) { return; }
    float max_V = i_movable->GetMaxVelocity();
    i_movable->SetVelocity(sf::Vector2f(
        (i_movable->GetVelocity().x / magnitude) * max_V,
        (i_movable->GetVelocity().y / magnitude) * max_V
    ));
}

const sf::Vector2f &S_Movement::GetTileFriction(unsigned int i_elevation, unsigned int i_x, unsigned int i_y) {
    Tile *t = nullptr;
    int elevation = static_cast<int>(i_elevation);
    while (!t && elevation >= 0) {
        t = m_gameMap->GetTile(i_x, i_y, i_elevation);
        --elevation;
    }
    return (t ? t->m_properties->m_friction : m_gameMap->GetDefaultTile()->m_friction);
}

void S_Movement::HandleEvent(const EntityId &i_entity,
                             const EntityEvent &i_event) {
    GAMELL_PROFILE_SCOPE("S_Movement::HandleEvent");
    switch (i_event) {
        case EntityEvent::Colliding_X:
            StopEntity(i_entity, Axis::x);
            break;

        case EntityEvent::Colliding_Y:
            StopEntity(i_entity, Axis::y);
            break;

        default:
            break;
    }
}

void S_Movement::Notify(const Message &i_message) {
    GAMELL_PROFILE_SCOPE("S_Movement::Notify");
    EntityManagerNew *eMgr = m_systemMgr->GetEntityManager();
    EntityMessage m = (EntityMessage) i_message.m_type;

    switch (m) {
        case EntityMessage::Move:
            break;
        case EntityMessage::IsMoving: {
            auto currentState = (EntityState) i_message.m_oldState;
            if (!HasEntity(i_message.m_receiver)) { return; }
            C_Movable *movable = eMgr->GetComponent<C_Movable>(i_message.m_receiver, Component::Movable);
            if (movable->GetVelocity() != sf::Vector2f(0.f, 0.f)) {
                return;
            }
            switch (currentState) {
                case EntityState::Run: {
                    m_systemMgr->AddEvent(i_message.m_receiver, (EventId) EntityEvent::Became_Idle);
                    break;
                }
                case EntityState::Run_Crouch: {
                    m_systemMgr->AddEvent(i_message.m_receiver, (EventId) EntityEvent::Became_CrouchIdle);
                    break;
                }
                //TO DO FOR Run targeting idle state
                default:
                    break;
            }
        }
        case EntityMessage::State_Changed:
            break;
        case EntityMessage::Direction_Changed:
            break;
        case EntityMessage::Dead:
            break;
        default:
            break;
    }
}

void S_Movement::LoadMaterial(const std::string &i_materialName) {
}

void S_Movement::LoadMaterials() {
}

void S_Movement::StopEntity(const EntityId &i_entity, const Axis &i_axis) {
    C_Movable *movable = m_systemMgr->GetEntityManager()->GetComponent<C_Movable>(i_entity, Component::Movable);
    if (i_axis == Axis::x) {
        movable->SetVelocity(sf::Vector2f(0.f, movable->GetVelocity().y));
    } else if (i_axis == Axis::y) {
        movable->SetVelocity(sf::Vector2f(movable->GetVelocity().x, 0.f));
    }
}

void S_Movement::SetDirection(const EntityId &entity, const Direction &direction) {
    C_Movable *movable =
            m_systemMgr->GetEntityManager()->GetComponent<C_Movable>(
                entity, Component::Movable);

    if (!movable) return;

    if (movable->GetDirection() != direction) {
        // Facing changes must not cancel movement velocity. In particular, the
        // horizontal direction is processed before the vertical direction for a
        // diagonal move, and clearing velocity here makes the vertical handler
        // mistake that move for a vertical-only move.
        movable->SetDirection(direction);

        Message msg((MessageType) EntityMessage::Direction_Changed);
        msg.m_receiver = entity;
        msg.m_int = static_cast<int>(direction);
        m_systemMgr->GetMessageHandler()->Dispatch(msg);
    }
}

void S_Movement::SetMap(Map *i_gameMap) { m_gameMap = i_gameMap; }

void S_Movement::SetWorld(World *i_world) {
    m_world = i_world;
}
