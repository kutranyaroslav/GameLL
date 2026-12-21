#include "dev/Profiler.h"
#include "S_SheetAnimation.h"
#include "C_HP.h"

#include "C_Interactable.h"
#include "C_Movable.h"
#include "C_Type.h"
#include "C_Interactable.h"
#include "C_Weapon.h"
#include "S_Movement.h"

S_SheetAnimation::S_SheetAnimation(SystemManager *i_systemMgr) : S_Base(System::SheetAnimation, i_systemMgr) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::SpriteSheet);
    req.turnOnBit((unsigned int) Component::State);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::State_Changed, this);
}

void S_SheetAnimation::Update(float i_dT) {
    if (!std::isfinite(i_dT) || i_dT < 0.f) { return; }
    const auto dt = sf::microseconds(std::llround(double(i_dT) * 1.e6));
    GAMELL_PROFILE_COUNT(animationSteps, 1);
    GAMELL_PROFILE_COUNT(animationSeconds, dt.asMicroseconds() / 1.e6);
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    for (auto &entity: m_entities) {
        C_SpriteSheet *sprite = entities->GetComponent<C_SpriteSheet>(entity, Component::SpriteSheet);
        if (!sprite || !sprite->GetSpriteSheet()) { continue; }
        auto *sheet = sprite->GetSpriteSheet();
        auto *anim = sheet->GetCurrentAnim();
        const bool wasPlaying = anim && anim->IsPlaying();
        if (wasPlaying) {
            auto notify = [&](Frame frame) {
                Message msg((MessageType) EntityMessage::Frame_Change);
                msg.m_receiver = entity;
                msg.m_int = int(frame);
                m_systemMgr->GetMessageHandler()->Dispatch(msg);
                return sheet->GetCurrentAnim() == anim;
            };
            anim->Advance(dt, std::ref(notify));
        }

        if (wasPlaying && sheet->GetCurrentAnim() == anim && !anim->IsPlaying()) {
            if (anim->GetName() == "Hurt") {
                Message m2((MessageType) EntityMessage::Switch_State);
                m2.m_receiver = entity;
                m2.m_int = (int) EntityState::Idle;
                m_systemMgr->GetMessageHandler()->Dispatch(m2);
            } else if (anim->GetName() == "Attack_Melee" || anim->GetName() == "Attack_Crouch" ||
                       anim->GetName() == "Attack_Gun") {
                auto *state = entities->GetComponent<C_State>(entity, Component::State);
                if (!state) { continue; }
                Message m2((MessageType) EntityMessage::Switch_State);
                m2.m_receiver = entity;
                m2.m_int = (int) state->GetOldState();
                m_systemMgr->GetMessageHandler()->Dispatch(m2);
            }
        }
        auto door = m_doorAnimationToFinish.find(entity);
        if (door != m_doorAnimationToFinish.end()) {
            Anim_Base *animation = sprite->GetSpriteSheet()->GetCurrentAnim();

            const std::string expectedAnimation =
                    door->second ? "Door_Open" : "Door_Close";

            if (animation &&
                animation->GetName() == expectedAnimation &&
                !animation->IsPlaying()) {
                //door opened or closed
                Message msg((MessageType) EntityMessage::Interaction_Completed);
                msg.m_receiver = entity;
                msg.m_int = door->second ? 1 : 0;

                m_doorAnimationToFinish.erase(door);
                m_systemMgr->GetMessageHandler()->Dispatch(msg);
            }
        }
    }
}

void S_SheetAnimation::Notify(const Message &i_message) {
    GAMELL_PROFILE_SCOPE("Animation / State change");
    if (!HasEntity(i_message.m_receiver)) { return; }
    EntityMessage m = (EntityMessage) i_message.m_type;
    C_SpriteSheet *sprite = m_systemMgr->GetEntityManager()->GetComponent<C_SpriteSheet>(
        i_message.m_receiver, Component::SpriteSheet);
    C_Movable *mov = m_systemMgr->GetEntityManager()->GetComponent<C_Movable>(i_message.m_receiver, Component::Movable);

    if (!sprite || !sprite->GetSpriteSheet()) { return; }
    SpriteSheet *sheet = sprite->GetSpriteSheet();
    switch (m) {
        case EntityMessage::State_Changed: {
            EntityState s = (EntityState) i_message.m_int;
            switch (s) {
                case EntityState::Idle: {
                    sheet->SetStateAnimation(EntityState::Idle, "Idle", true, true);
                    break;
                }
                case EntityState::Walking: { break; } // Add this line
                case EntityState::Run: {
                    sheet->SetStateAnimation(EntityState::Run, "Run", true, true);
                    break;
                }
                case EntityState::Hurt: {
                    sheet->SetStateAnimation(EntityState::Hurt, "Hurt", true, false);
                    break;
                }
                case EntityState::Dying: {
                    sheet->SetStateAnimation(EntityState::Dying, "Dying", true, false);
                    break;
                }
                case EntityState::Reload: {
                    sheet->SetStateAnimation(EntityState::Reload, "Reload", true, false);
                    break;
                }
                case EntityState::Attack_Crouch: {
                    sheet->SetStateAnimation(EntityState::Attack_Crouch, "Attack_Crouch", true, false);
                    break;
                }
                case EntityState::Attack_Gun: {
                    sheet->SetStateAnimation(EntityState::Attack_Gun, "Attack_Gun", true, false);
                    C_Weapon *weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(
                        i_message.m_receiver, Component::Weapon);
                    if (!weapon) { break; }
                    auto attack = weapon->TakePendingAttack();
                    if (attack == std::nullopt) { break; }
                    int receiver = attack->target;
                    int damage = attack->damage;
                    int dir = (int) attack->AttackDirection;
                    Message m((MessageType) EntityMessage::Attack_Finished);
                    m.m_receiver = receiver;
                    m.m_int = damage;
                    m_systemMgr->GetMessageHandler()->Dispatch(m);
                    Message m2((MessageType) EntityMessage::Direction_Changed);
                    m2.m_receiver = receiver;
                    m2.m_int = dir;
                    m_systemMgr->GetMessageHandler()->Dispatch(m2);
                    // A fatal hit already switched the target to Dying; Hurt would undo it.
                    C_HP *targetHp = m_systemMgr->GetEntityManager()->GetComponent<C_HP>(receiver, Component::HP);
                    if (!targetHp || targetHp->GetHealth() > 0) {
                        Message m1((MessageType) EntityMessage::Switch_State);
                        m1.m_receiver = receiver;
                        m1.m_int = (int) EntityState::Hurt;
                        m_systemMgr->GetMessageHandler()->Dispatch(m1);
                    }
                    break;
                }
                case EntityState::Targeting: {
                    sheet->SetStateAnimation(EntityState::Targeting_Run, "Targeting", true, true);
                    break;
                }
                case EntityState::Targeting_Run: {
                    sheet->SetStateAnimation(EntityState::Targeting_Run, "Targeting_Run", true, true);
                    break;
                }
                case EntityState::Attack_Melee: {
                    sheet->SetStateAnimation(EntityState::Attack_Melee, "Attack_Melee", true, false);
                    C_Weapon *weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(
                        i_message.m_receiver, Component::Weapon);
                    if (!weapon) { break; }
                    auto attack = weapon->TakePendingAttack();
                    if (attack == std::nullopt) { break; }
                    int receiver = attack->target;
                    int damage = attack->damage;
                    int dir = (int) attack->AttackDirection;
                    Message m((MessageType) EntityMessage::Attack_Finished);
                    m.m_receiver = receiver;
                    m.m_int = damage;
                    m_systemMgr->GetMessageHandler()->Dispatch(m);
                    Message m2((MessageType) EntityMessage::Direction_Changed);
                    m2.m_receiver = receiver;
                    m2.m_int = dir;
                    m_systemMgr->GetMessageHandler()->Dispatch(m2);
                    // A fatal hit already switched the target to Dying; Hurt would undo it.
                    C_HP *targetHp = m_systemMgr->GetEntityManager()->GetComponent<C_HP>(receiver, Component::HP);
                    if (!targetHp || targetHp->GetHealth() > 0) {
                        Message m1((MessageType) EntityMessage::Switch_State);
                        m1.m_receiver = receiver;
                        m1.m_int = (int) EntityState::Hurt;
                        m_systemMgr->GetMessageHandler()->Dispatch(m1);
                    }
                    break;
                }
                case EntityState::Idle_Crouch: {
                    sheet->SetStateAnimation(EntityState::Idle_Crouch, "Idle_Crouch", true, true);
                    break;
                }
                case EntityState::Run_Crouch: {
                    sheet->SetStateAnimation(EntityState::Run_Crouch, "Run_Crouch", true, true);
                    break;
                }
            }
            break;
        }
    }
}

bool S_SheetAnimation::ChangeAnimation(const EntityId &i_entity, const std::string &i_anim, bool i_play, bool i_loop) {
    EntityManagerNew *entities = m_systemMgr->GetEntityManager();
    if (!entities) { return false; }
    C_SpriteSheet *sheet = entities->GetComponent<C_SpriteSheet>(i_entity, Component::SpriteSheet);
    if (!sheet || !sheet->GetSpriteSheet()) { return false; }
    return sheet->GetSpriteSheet()->SetAnimation(i_anim, i_play, i_loop);
}

void S_SheetAnimation::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
    switch (i_event) {
        case EntityEvent::Door_Open:
            if (ChangeAnimation(i_entity, "Door_Open", true, false)) {
                m_doorAnimationToFinish[i_entity] = true;
            }
            break;

        case EntityEvent::Door_Close:
            if (ChangeAnimation(i_entity, "Door_Close", true, false)) {
                m_doorAnimationToFinish[i_entity] = false;
            }
            break;
        case EntityEvent::Spawned: {
            auto *entities = m_systemMgr->GetEntityManager();
            auto *state = entities->GetComponent<C_State>(i_entity, Component::State);
            auto *sprite = entities->GetComponent<C_SpriteSheet>(i_entity, Component::SpriteSheet);
            auto *type = entities->GetComponent<C_Type>(i_entity, Component::Type);
            auto *interactable = entities->GetComponent<C_Interactable>(i_entity, Component::Interactable);
            if (state && sprite && type) {
                EntityType entity = type->GetType();
                switch (entity) {
                    case EntityType::Player: {
                        sprite->GetSpriteSheet()->SetStateAnimation(state->GetState(), "Idle", true, true);
                        break;
                    }
                    case EntityType::NPC: {
                        sprite->GetSpriteSheet()->SetStateAnimation(state->GetState(), "Idle", true, true);
                        break;
                    }
                    case EntityType::Door: {
                        if (!interactable) { return; }
                        interactable->GetDoorOpened()
                            ? sprite->GetSpriteSheet()->
                            SetStateAnimation(state->GetState(), "Door_Opened", true, true)
                            : sprite->GetSpriteSheet()->SetStateAnimation(state->GetState(), "Door_Closed", true, true);
                        break;
                    }
                    case EntityType::Item: {
                        EntityState entityState = state->GetState();
                        switch (entityState) {
                            case EntityState::Uniteracted: {
                                sprite->GetSpriteSheet()->SetStateAnimation(
                                    state->GetState(), "Uniteracted", true, true);
                                break;
                            }
                            case EntityState::Interacted: {
                                sprite->GetSpriteSheet()->
                                        SetStateAnimation(state->GetState(), "Interacted", true, true);
                                break;
                            }
                        }
                    }
                    default:
                        break;
                }
            }
        }
        default:
            break;
    }
}

void S_SheetAnimation::LoadMaterial(const std::string &i_materialName) {
}

void S_SheetAnimation::LoadMaterials() {
}
