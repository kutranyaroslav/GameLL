//
// Created by mariakutran on 29.11.2026.
//

#include "S_Weapon.h"
#include "C_SpriteSheet.h"
#include "C_Weapon.h"
S_Weapon::S_Weapon(SystemManager *i_systemManager): S_Base(System::Weapon ,i_systemManager) {
    Bitmask req;
    req.turnOnBit((unsigned int)Component::Weapon);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Gun, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Crouch, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Melee, this);
}

void S_Weapon::Update(float i_dT) {
}

void S_Weapon::Notify(const Message &i_message) {
    EntityMessage m = (EntityMessage)i_message.m_type;
    switch (m) {
        case EntityMessage::Attack_Gun: {
            HandleGunAttack(i_message.m_sender, i_message.m_receiver, i_message.m_int );
            break;
        }
        case EntityMessage::Attack_Crouch: {
            HandleCrouchAttack(i_message.m_sender,i_message.m_receiver, i_message.m_int);
            break;
        }
        case EntityMessage::Attack_Melee: {
            HandleMeleeAttack(i_message.m_sender, i_message.m_receiver, i_message.m_int);
            break;
        }

    }

}

void S_Weapon::HandleEvent(const EntityId &i_entity, const EntityEvent &i_event) {
}

void S_Weapon::LoadMaterial(const std::string &i_materialName) {
}

void S_Weapon::LoadMaterials() {
}
// sender-> Animation Attack->  receiver-> Animation Hurt receiver-> handle damage
//i_sender the one who attacked and i_receiver the one who gets hurted
void S_Weapon::HandleCrouchAttack(const EntityId &i_sender, const EntityId &i_receiver, const int &i_damage) {
    C_SpriteSheet* sprite = m_systemMgr->GetEntityManager()->GetComponent<C_SpriteSheet>(i_receiver, Component::SpriteSheet);
    if (!sprite){return; }
    C_Weapon* weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_receiver, Component::Weapon);
    if (!weapon){return;}
    PendingAttack attack;
    attack.target = i_receiver;
    attack.damage = i_damage;
    weapon->AddPendingAttack(attack);
    Message m((MessageType)EntityMessage::Switch_State);
    m.m_receiver = i_sender;
    m.m_int = 4;
    m_systemMgr->GetMessageHandler()->Dispatch(m);

}

void S_Weapon::HandleGunAttack(const EntityId &i_sender, const EntityId &i_receiver, const int &i_damage) {
    C_SpriteSheet* sprite = m_systemMgr->GetEntityManager()->GetComponent<C_SpriteSheet>(i_receiver, Component::SpriteSheet);
    if (!sprite){return; }
    C_Weapon* weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_receiver, Component::Weapon);
    if (!weapon){return;}
    PendingAttack attack;
    attack.target = i_receiver;
    attack.damage = i_damage;
    weapon->AddPendingAttack(attack);
    Message m((MessageType)EntityMessage::Switch_State);
    m.m_receiver = i_sender;
    m.m_int = 2;
    m_systemMgr->GetMessageHandler()->Dispatch(m);

}

void S_Weapon::HandleMeleeAttack(const EntityId &i_sender, const EntityId &i_receiver, const int &i_damage) {
    C_SpriteSheet* sprite = m_systemMgr->GetEntityManager()->GetComponent<C_SpriteSheet>(i_receiver, Component::SpriteSheet);
    if (!sprite){return; }
    C_Weapon* weapon = m_systemMgr->GetEntityManager()->GetComponent<C_Weapon>(i_receiver, Component::Weapon);
    if (!weapon){return;}
    PendingAttack attack;
    attack.target = i_receiver;
    attack.damage = i_damage;
    weapon->AddPendingAttack(attack);
    Message m((MessageType)EntityMessage::Switch_State);
    m.m_receiver = i_sender;
    m.m_int = 3;
    m_systemMgr->GetMessageHandler()->Dispatch(m);

}
