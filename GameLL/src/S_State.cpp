#include "dev/Profiler.h"
#include "S_State.h"
#include "S_Movement.h"
#include "S_Control.h"

S_State::S_State(SystemManager *i_systemMgr) : S_Base(System::State, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::State);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Move, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Switch_State, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Save_PreviousState, this);
}

void S_State::Update(float i_dT) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (auto &entity: m_entities) {
        C_State *state = entities->GetComponent<C_State>(entity, Component::State);
        if (state == nullptr) { return; }
        const auto current = state->GetState();
        if (current == EntityState::Walking || current == EntityState::Run || current == EntityState::Run_Crouch) {
            if (state->GetDelay() > 0.f) {
                state->GetDelay() -= i_dT;
                continue;
            }
            Message msg((MessageType) EntityMessage::IsMoving);
            msg.m_receiver = entity;
            msg.m_oldState = (int) current;
            m_systemMgr->GetMessageHandler()->Dispatch(msg);
        }
    }
}

void S_State::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
    GAMELL_PROFILE_SCOPE("S_State::HandleEvent");
    switch (i_event) {
        case EntityEvent::Became_Idle: {
            ChangeState(i_entity, EntityState::Idle, false);
            break;
        }
        case EntityEvent::Became_CrouchIdle: {
            ChangeState(i_entity, EntityState::Idle_Crouch, false);
            break;
        }
        default:
            break;
    }
}

void S_State::Notify(const Message &i_msg) {
    GAMELL_PROFILE_SCOPE("S_State::Notify");
    if (!HasEntity(i_msg.m_receiver)) { return; }
    EntityMessage m = (EntityMessage) i_msg.m_type;
    switch (m) {
        case EntityMessage::Move: {
            C_State *state = m_systemMgr->GetEntityManager()->GetComponent<C_State>(i_msg.m_receiver, Component::State);
            const auto current = state->GetState();
            if (current == EntityState::Dying || current == EntityState::Attack_Melee) {
                return;
            }
            EntityEvent e;
            if (i_msg.m_int == (int) Direction::Up) {
                e = EntityEvent::Moving_Up;
            } else if (i_msg.m_int == (int) Direction::Down) {
                e = EntityEvent::Moving_Down;
            } else if (i_msg.m_int == (int) Direction::Left) {
                e = EntityEvent::Moving_Left;
            } else if (i_msg.m_int == (int) Direction::Right) {
                e = EntityEvent::Moving_Right;
            }
            m_systemMgr->AddEvent(i_msg.m_receiver, (EventId) e);
            switch (current) {
                case EntityState::Idle: {
                    ChangeState(i_msg.m_receiver, EntityState::Run, false);
                    break;
                }
                case EntityState::Idle_Crouch: {
                    ChangeState(i_msg.m_receiver, EntityState::Run_Crouch, false);
                    break;
                }
                case EntityState::Targeting: {
                    ChangeState(i_msg.m_receiver, EntityState::Targeting_Run, false);
                    break;
                }
                default:
                    break;
            }
            m_systemMgr->GetEntityManager()->GetComponent<C_State>(i_msg.m_receiver, Component::State)->SetDelay(0.4f);
            break;
        }


        case EntityMessage::Switch_State: {
            ChangeState(i_msg.m_receiver, (EntityState) i_msg.m_int, false);
            if (i_msg.m_oldState > 0) {
                SaveOldState(i_msg.m_receiver, (EntityState) i_msg.m_oldState);
            }
            break;
        }
        case EntityMessage::Save_PreviousState: {
            SaveOldState(i_msg.m_receiver, (EntityState) i_msg.m_oldState);
            break ;
        }
    }
}

void S_State::LoadMaterial(const std::string &i_materialName) {
}

void S_State::LoadMaterials() {
}

void S_State::ChangeState(
    const EntityId &i_entity,
    const EntityState &i_state,
    const bool &i_force) {
    GAMELL_PROFILE_SCOPE("S_State::ChangeState");
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    C_State *state =
            entities->GetComponent<C_State>(i_entity, Component::State);

    if (!state) return;
    if (!i_force && state->GetState() == EntityState::Dying) return;

    Message msg((MessageType) EntityMessage::State_Changed);
    msg.m_oldState = static_cast<int>(state->GetState());
    msg.m_receiver = i_entity;
    msg.m_int = static_cast<int>(i_state);

    state->SetState(i_state);
    m_systemMgr->GetMessageHandler()->QueueMessage(msg);
}

void S_State::SaveOldState(const EntityId &i_entity, const EntityState &i_state) {
    C_State *state = m_systemMgr->GetEntityManager()->GetComponent<C_State>(i_entity, Component::State);
    if (!state) { return; }
    state->SetOldState(i_state);
}
