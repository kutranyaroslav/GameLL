//
// Created by mariakutran on 27.11.2026.
//

#include "dev/Profiler.h"
#include "S_HP.h"
#include "C_HP.h"
#include "C_Type.h"
#include "S_Lighting.h"
#include "Window.h"
#include "StateManager.h"
#include <algorithm>

S_HP::S_HP(SystemManager *i_systemManager) : S_Base(System::Health, i_systemManager) {
    Bitmask req;
    req.turnOnBit((unsigned int) Component::HP);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Map_Changed, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Finished, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Healed, this);
}

void S_HP::Update(float i_dT) {
}

void S_HP::Notify(const Message &i_message) {
    GAMELL_PROFILE_SCOPE("S_HP::Notify");
    EntityMessage m = (EntityMessage) i_message.m_type;
    switch (m) {
        case EntityMessage::Map_Changed: {
            break;
        }
        case EntityMessage::Attack_Finished: {
            C_HP *hp = m_systemMgr->GetEntityManager()
                    ->GetComponent<C_HP>(i_message.m_receiver, Component::HP);
            if (!hp) { break; }
            const bool wasAlive = hp->GetHealth() > 0;
            HandleDamage(i_message.m_int, i_message.m_receiver);
            // Only the hit that ends a life kills: hitting a corpse again must not
            // restart the dying state or send Dead twice.
            if (wasAlive && hp->GetHealth() <= 0) {
                SetDead(i_message.m_receiver);
            }
            break;
        }
        case EntityMessage::Healed: {
            HandleHeal(i_message.m_int, i_message.m_receiver);
            break;
        }
        default:
            break;
    }
}

void S_HP::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_HP::LoadMaterial(const std::string &i_materialName) {
}

void S_HP::LoadMaterials() {
}

void S_HP::SetPlayer(const EntityId &i_player) {
    m_player = i_player;
}

void S_HP::HandleDamage(const int &i_damage, const EntityId &i_target) {
    GAMELL_PROFILE_SCOPE("S_HP::HandleDamage");
    C_HP *hp = m_systemMgr->GetEntityManager()->GetComponent<C_HP>(i_target, Component::HP);
    C_Type *type = m_systemMgr->GetEntityManager()->GetComponent<C_Type>(i_target, Component::Type);
    if (!hp || !type) { return; }
    int health = hp->GetHealth();
    health -= i_damage;
    hp->SetHealth(health);
    constexpr float maxWidth = 100.f;
    float x = maxWidth * (hp->GetHealth() / 100.f);
    hp->GetHealthBar()->setSize(
        sf::Vector2f(x, hp->GetHealthBar()->getSize().y));
    if (type->GetType() == EntityType::Player) {
        ApplyLighting();
        if (i_damage > 0) { PlayerHitFeedback(i_damage); }
    }
}

void S_HP::PlayerHitFeedback(int i_damage) {
    SharedContext *context = m_systemMgr->GetSharedContext();
    if (!context || !context->m_wind) { return; }
    ScreenFeedback &feedback = context->m_wind->GetFeedback();
    // A 40-damage hit is a full shake; a dim red flash fades out in under half a second.
    feedback.AddTrauma(std::min(1.f, static_cast<float>(i_damage) / 40.f));
    feedback.Flash(sf::Color(150, 15, 15, 110), 0.4f);
}

void S_HP::HandleHeal(const int &i_hp, const EntityId &i_target) {
    GAMELL_PROFILE_SCOPE("S_HP::HandleHeal");
    C_HP *hp = m_systemMgr->GetEntityManager()->GetComponent<C_HP>(i_target, Component::HP);
    C_Type *type = m_systemMgr->GetEntityManager()->GetComponent<C_Type>(i_target, Component::Type);
    if (!hp || !type) { return; }
    float health = hp->GetHealth();
    health += i_hp;
    hp->SetHealth(health);
    if (type->GetType() == EntityType::Player) {
        ApplyLighting();
    }
}

void S_HP::SetDead(const int &i_receiver) {
    C_HP *hp = m_systemMgr->GetEntityManager()->GetComponent<C_HP>(i_receiver, Component::HP);
    if (hp->GetHealth() <= 0) {
        Message m((MessageType) EntityMessage::Switch_State);
        m.m_receiver = i_receiver;
        m.m_int = (int) EntityState::Dying;
        m_systemMgr->GetMessageHandler()->Dispatch(m);
        Message m1((MessageType) EntityMessage::Dead);
        m1.m_receiver = i_receiver;
        m_systemMgr->GetMessageHandler()->Dispatch(m1);
    }
}

void S_HP::ApplyLighting() {
    if (m_player == InvalidEntityId) { return; }
    C_HP *hp = m_systemMgr->GetEntityManager()->GetComponent<C_HP>(m_player, Component::HP);
    if (!hp) { return; }
    S_Lighting *lighting = m_systemMgr->GetSystem<S_Lighting>(System::Lighting);
    if (!lighting) { return; }
    int health = hp->GetHealth();
    health > 20
        ? lighting->SetAmbient(lighting->GetIntitialAmbient())
        : lighting->SetAmbient(sf::Color(125, 50, 60));
}
