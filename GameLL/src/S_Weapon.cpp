//
// Created by mariakutran on 29.11.2026.
//

#include "S_Weapon.h"
#include "C_SpriteSheet.h"
#include "C_Weapon.h"
#include "C_Movable.h"
S_Weapon::S_Weapon(SystemManager *i_systemManager): S_Base(System::Weapon ,i_systemManager) {
    Bitmask req;
    req.turnOnBit((unsigned int)Component::Weapon);
    req.turnOnBit((unsigned int)Component::Movable);
    req.turnOnBit((unsigned int)Component::Position);
    m_requiredComponents.push_back(req);
    req.Clear();
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Gun, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Crouch, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Attack_Melee, this);
    m_systemMgr->GetMessageHandler()->Subscribe(EntityMessage::Weapon_Equiped, this);

}

void S_Weapon::Update(float i_dT) {

}

void S_Weapon::Notify(const Message &i_message) {
    EntityMessage m = (EntityMessage)i_message.m_type;
    C_State* state = m_systemMgr->GetEntityManager()->GetComponent<C_State>(i_message.m_sender, Component::State);
    if (state->GetState() == EntityState::Attack_Crouch || state->GetState() == EntityState::Attack_Gun
        || state->GetState() == EntityState::Attack_Melee) {return;}
    switch (m) {
        case EntityMessage::Attack_Gun: {
            HandleGunAttack(i_message.m_sender, i_message.m_receiver );
            break;
        }
        case EntityMessage::Attack_Crouch: {
            HandleCrouchAttack(i_message.m_sender,i_message.m_receiver);
            break;
        }
        case EntityMessage::Attack_Melee: {
            HandleMeleeAttack(i_message.m_sender, i_message.m_receiver);
            break;
        }
        case EntityMessage::Weapon_Equiped: {
            C_Weapon* weapon = m_systemMgr->GetEntityManager()->
            GetComponent<C_Weapon>(i_message.m_receiver, Component::Weapon);
            if (!weapon){break;}
            weapon->SetWeaponEquiped(true);
            weapon->SetWeaponSelected(i_message.m_sender);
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
void S_Weapon::HandleCrouchAttack(const EntityId &i_sender, const EntityId &i_receiver) {
    auto entityMgr = m_systemMgr->GetEntityManager();
    C_Weapon* weapon = entityMgr->GetComponent<C_Weapon>(i_sender, Component::Weapon);
    if (!weapon) { return; }
    Items::ItemId weaponSelected = weapon->GetSelectedItem();
    const auto* item = m_systemMgr->GetSharedContext()
    ->m_itemManager->GetItemDef(weaponSelected);

    if (!item) {
        std::cerr << "Melee: invalid weapon ID "
                  << weaponSelected << '\n';
        return;
    }
    C_Position* senderPos = entityMgr->GetComponent<C_Position>(i_sender, Component::Position);
    if (!senderPos) { return; }
    C_State* senderState = entityMgr->GetComponent<C_State>(i_sender, Component::State);
    if (!senderState) { return; }
    C_Movable* senderDir = entityMgr->GetComponent<C_Movable>(i_sender, Component::Movable);
    if (!senderDir) { return; }
    C_Position* receiverPos = entityMgr->GetComponent<C_Position>(i_receiver, Component::Position);
    C_Movable* receiverDir = entityMgr->GetComponent<C_Movable>(i_receiver, Component::Movable);
    // Only process hit registration and auto-facing if a valid receiver exists and is in range
    if (receiverDir && receiverPos && weapon->TargetReachable(EntityState::Attack_Crouch, senderPos->GetPosition(),
        receiverPos->GetPosition(), senderDir->GetDirection())) {
        Direction attackDir = weapon->GetAttackDir(receiverPos->GetPosition(),
            senderPos->GetPosition(), receiverDir->GetDirection() );
        PendingAttack attack;
        attack.target = i_receiver;
        attack.damage = item->m_damage;
        attack.AttackDirection = attackDir;
        weapon->AddPendingAttack(attack);
        int direction = (int)weapon->GetAttackDir(senderPos->GetPosition(),
            receiverPos->GetPosition(), senderDir->GetDirection());

        Message m2((MessageType)EntityMessage::Direction_Changed);
        m2.m_receiver = i_sender;
        m2.m_int = direction;
        m_systemMgr->GetMessageHandler()->Dispatch(m2);
        }
    //always plays the animation
    Message m1((MessageType)EntityMessage::Switch_State);
    m1.m_receiver = i_sender;
    m1.m_int = 4;
    m_systemMgr->GetMessageHandler()->Dispatch(m1);
}


void S_Weapon::HandleGunAttack(const EntityId &i_sender, const EntityId &i_receiver) {
    auto entityMgr = m_systemMgr->GetEntityManager();
    C_Weapon* weapon = entityMgr->GetComponent<C_Weapon>(i_sender, Component::Weapon);
    if (!weapon) { return; }
    if (!weapon->GetWeaponEquiped());
    Items::ItemId weaponSelected = weapon->GetSelectedItem();
    const auto* item = m_systemMgr->GetSharedContext()
    ->m_itemManager->GetItemDef(weaponSelected);

    if (!item) {
        std::cerr << "Melee: invalid weapon ID "
                  << weaponSelected << '\n';
        return;
    }
    C_Position* senderPos = entityMgr->GetComponent<C_Position>(i_sender, Component::Position);
    if (!senderPos) { return; }
    C_State* senderState = entityMgr->GetComponent<C_State>(i_sender, Component::State);
    if (!senderState) { return; }
    C_Movable* senderDir = entityMgr->GetComponent<C_Movable>(i_sender, Component::Movable);
    if (!senderDir) { return; }
    C_Position* receiverPos = entityMgr->GetComponent<C_Position>(i_receiver, Component::Position);
    C_Movable* receiverDir = entityMgr->GetComponent<C_Movable>(i_receiver, Component::Movable);
    // Only process hit registration and auto-facing if a valid receiver exists and is in range
    if (receiverDir && receiverPos && weapon->TargetReachable(EntityState::Attack_Crouch, senderPos->GetPosition(),
        receiverPos->GetPosition(), senderDir->GetDirection())) {
        Direction attackDir = weapon->GetAttackDir(receiverPos->GetPosition(),
            senderPos->GetPosition(), receiverDir->GetDirection() );
        PendingAttack attack;
        attack.target = i_receiver;
        attack.damage = item->m_damage;
        attack.AttackDirection = attackDir;
        weapon->AddPendingAttack(attack);
        int direction = (int)weapon->GetAttackDir(senderPos->GetPosition(),
            receiverPos->GetPosition(), senderDir->GetDirection());

        Message m2((MessageType)EntityMessage::Direction_Changed);
        m2.m_receiver = i_sender;
        m2.m_int = direction;
        m_systemMgr->GetMessageHandler()->Dispatch(m2);
        }
    //always plays the animation
    Message m1((MessageType)EntityMessage::Switch_State);
    m1.m_receiver = i_sender;
    m1.m_int = 2;
    m_systemMgr->GetMessageHandler()->Dispatch(m1);

}

void S_Weapon::HandleMeleeAttack(const EntityId &i_sender, const EntityId &i_receiver) {
    auto entityMgr = m_systemMgr->GetEntityManager();

    C_Weapon* weapon = entityMgr->GetComponent<C_Weapon>(i_sender, Component::Weapon);
    if (!weapon) { return; }
    Items::ItemId weaponSelected = weapon->GetSelectedItem();
    const auto* item = m_systemMgr->GetSharedContext()
    ->m_itemManager->GetItemDef(weaponSelected);

    if (!item) {
        std::cerr << "Melee: invalid weapon ID "
                  << weaponSelected << '\n';
        return;
    }

const int damage = item->m_damage;
    C_Position* senderPos = entityMgr->GetComponent<C_Position>(i_sender, Component::Position);
    if (!senderPos) { return; }
    C_State* senderState = entityMgr->GetComponent<C_State>(i_sender, Component::State);
    if (!senderState) { return; }
    C_Movable* senderDir = entityMgr->GetComponent<C_Movable>(i_sender, Component::Movable);
    if (!senderDir) { return; }
    C_Position* receiverPos = entityMgr->GetComponent<C_Position>(i_receiver, Component::Position);
    C_Movable* receiverDir = entityMgr->GetComponent<C_Movable>(i_receiver, Component::Movable);
    // Only process hit registration and auto-facing if a valid receiver exists and is in range
    if (receiverDir && receiverPos && weapon->TargetReachable(EntityState::Attack_Crouch, senderPos->GetPosition(),
        receiverPos->GetPosition(), senderDir->GetDirection())) {
        Direction attackDir = weapon->GetAttackDir(receiverPos->GetPosition(),
            senderPos->GetPosition(), receiverDir->GetDirection() );
        PendingAttack attack;
        attack.target = i_receiver;
        attack.damage = damage;
        attack.AttackDirection = attackDir;
        weapon->AddPendingAttack(attack);
        int direction = (int)weapon->GetAttackDir(senderPos->GetPosition(),
            receiverPos->GetPosition(), senderDir->GetDirection());

        Message m2((MessageType)EntityMessage::Direction_Changed);
        m2.m_receiver = i_sender;
        m2.m_int = direction;
        m_systemMgr->GetMessageHandler()->Dispatch(m2);
        }
    //always plays the animation
    Message m1((MessageType)EntityMessage::Switch_State);
    m1.m_receiver = i_sender;
    m1.m_int = 3;
    m_systemMgr->GetMessageHandler()->Dispatch(m1);

}
